
#pragma once
#include "QuestDBStore.h"
#include <spdlog/spdlog.h>
#include <format>
#include <pqxx/params>

using namespace std::chrono_literals;

QuestDBStore::QuestDBStore(std::string_view ilp_addr, std::string_view pg_conn)
    : ilp_addr_(ilp_addr)
    , pg_conn_str_(pg_conn)
    , queue_(65536)
    , qdb_buffer(nullptr)
{
}

QuestDBStore::~QuestDBStore() 
{ 
    stop();
}

void QuestDBStore::start()
{
    running_ = true;

    /* ---------- 1. 初始化 QuestDB ILP ---------- */
    try {
        // 用官方提供的静态工厂：opts::from_conf 或 opts + line_sender
        qdb::opts opt{ qdb::protocol::tcp,
                                   ilp_addr_,
                                   9009 };       // 9009 是默认 ILP 端口
        qdb_sender = std::make_unique<qdb::line_sender>(opt);
        spdlog::info("QuestDB ILP connected to {}", ilp_addr_);
    }
    catch (const std::exception& e) {
        spdlog::warn("QuestDB ILP start failed: {}, will use PG only", e.what());
    }

    /* ---------- 2. 初始化 PostgreSQL ---------- */
    try {
        pg_conn_ = std::make_unique<pqxx::connection>(pg_conn_str_);
        pg_tx_ = std::make_unique<pqxx::work>(*pg_conn_);
        pg_tx_->exec0(R"(
            CREATE TABLE IF NOT EXISTS tick(
                ts            TIMESTAMP,
                instrument    SYMBOL,
                price         DOUBLE,
                volume        LONG,
                open_interest DOUBLE,
                bid1          DOUBLE,
                ask1          DOUBLE
            ) TIMESTAMP(ts) PARTITION BY DAY;
        )");
        pg_tx_->commit();
        pg_tx_ = std::make_unique<pqxx::work>(*pg_conn_);
        spdlog::info("PostgreSQL connected & table ensured");
    }
    catch (const std::exception& e) {
        spdlog::error("PostgreSQL start failed: {}", e.what());
        throw;
    }

    /* ---------- 3. 启动落盘线程 ---------- */
    worker_ = std::thread([this]
        {
        CleanTick tick;
        while (running_) {
            while (queue_.Pop(tick)) write_pg(tick);
            flush_ilp();
            std::this_thread::sleep_for(100ms);
        }
        while (queue_.Pop(tick)) write_pg(tick);
        flush_ilp();
        flush_pg();
        });

    spdlog::info("QuestDBStore started");
}

void QuestDBStore::stop()
{
    running_ = false;
    if (worker_.joinable())
        worker_.join();

    flush_ilp();
    flush_pg();

    if (qdb_sender)
        qdb_sender->close();

    spdlog::info("QuestDBStore stopped");
}

/* -------------------- 写接口 -------------------- */
void QuestDBStore::write(const CleanTick& tick)
{
    write_ilp(tick);          // 高速 ILP

    if (!queue_.Push(tick))   // 降级 PG
        spdlog::warn("Store queue full, drop tick");
}

/* -------------------- ILP 部分 -------------------- */
void QuestDBStore::write_ilp(const CleanTick& tick)
{
    if (!qdb_sender) return;

    /* 1. 攒行数到 1w 再真正构造 buffer，避免频繁 new_buffer */
    qdb_rows_++;
    if (qdb_buffer == nullptr)
    {
        *qdb_buffer = qdb_sender->new_buffer(64 * 1024);
    }

    /* 2. 填一行：tick,instrument=IF2409 price=3800,volume=100 1690000000000000000 */
    qdb_buffer->table("tick")
        .symbol("instrument", tick.instrument)
        .column("price", tick.price)
        .column("volume", static_cast<int64_t>(tick.volume))
        .column("open_interest", tick.open_interest)
        .column("bid1", tick.bid1)
        .column("ask1", tick.ask1)
        .at(questdb::ingress::timestamp_nanos{ tick.ts_ns });

    if (qdb_rows_ >= 10000) flush_ilp();
}

void QuestDBStore::flush_ilp() {
    if (!qdb_sender || qdb_buffer->row_count() == 0) return;

    try
    {
        // 官方 API：发送并清空
        qdb_sender->flush(*qdb_buffer);
        qdb_buffer = nullptr;
        spdlog::debug("Flushed {} rows to QuestDB ILP", qdb_rows_);
    }
    catch (const std::exception& e) {
        spdlog::error("ILP flush failed: {}", e.what());
    }

    qdb_rows_ = 0;
    /* buffer 已被 flush 清空，可继续复用 */
}

/* -------------------- PostgreSQL 写入部分 -------------------- */
void QuestDBStore::write_pg(const CleanTick& tick) {
    try {
        pg_tx_->exec_params(
            "INSERT INTO tick(ts_ns,instrument,price,volume,open_interest,bid1,ask1) "
            "VALUES ($1,$2,$3,$4,$5,$6,$7)",
            static_cast<long long>(tick.ts_ns),
            tick.instrument, tick.price,
            static_cast<long long>(tick.volume),
            tick.open_interest, tick.bid1, tick.ask1
        );

        ++pg_rows_;
        if (pg_rows_ >= 10000) flush_pg();
    }
    catch (const std::exception& e) {
        spdlog::error("PG write failed: {}, tick dropped", e.what());
        try { pg_tx_->abort(); }
        catch (...) {}
        pg_tx_ = std::make_unique<pqxx::work>(*pg_conn_);
    }
}

void QuestDBStore::flush_pg()
{
    if (!pg_tx_ || pg_rows_ == 0) return;

    try {
        pg_tx_->commit();
        pg_tx_ = std::make_unique<pqxx::work>(*pg_conn_);
        spdlog::debug("Flushed {} rows to PostgreSQL", pg_rows_);
    }
    catch (const std::exception& e) {
        spdlog::error("PG commit failed: {}", e.what());
    }

    pg_rows_ = 0;
}

/* -------------------- 读接口 -------------------- */
std::vector<CleanTick>
QuestDBStore::read(std::string_view instrument, int64_t start_ns, int64_t end_ns)
{
    std::vector<CleanTick> out;
    if (!pg_conn_) return out;

    try {
        pqxx::work tx(*pg_conn_);
        auto sql = std::format(
            "SELECT ts,price,volume,open_interest,bid1,ask1 "
            "FROM tick "
            "WHERE instrument = {} "
            "  AND ts >= $1 "
            "  AND ts <  $2 "
            "ORDER BY ts;",
            tx.quote(instrument));          // 防注入

        auto res = tx.exec_params(sql, start_ns, end_ns);
        for (const auto& row : res)
        {
            CleanTick t;
            t.ts_ns = row["ts_ns"].as<long long>();  // 或 row[0].as<long long>()
            t.instrument = instrument;
            t.price = row[1].as<double>();
            t.volume = row[2].as<int64_t>();
            t.open_interest = row[3].as<double>();
            t.bid1 = row[4].as<double>();
            t.ask1 = row[5].as<double>();
            out.emplace_back(std::move(t));
        }
    }
    catch (const std::exception& e) {
        spdlog::error("read failed: {}", e.what());
    }

    return out;
}