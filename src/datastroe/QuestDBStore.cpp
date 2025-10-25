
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
    , qdb_sender(std::make_unique<qdb::line_sender>(
        qdb::opts{ qdb::protocol::tcp, ilp_addr_, 9009 }))
    , qdb_buffer(qdb_sender->new_buffer(64 * 1024))   // 直接构造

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
    // questdb 已经在构造函数中初始化了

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
            FutureTick tick;
            while (running_) {
                while (queue_.Pop(tick)) write_ilp(tick);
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
void QuestDBStore::write(const FutureTick& tick)
{
    write_ilp(tick);          // 高速 ILP

    if (!queue_.Push(tick))   // 降级 PG
        spdlog::warn("Store queue full, drop tick");
}

/* -------------------- ILP 部分 -------------------- */
void QuestDBStore::write_ilp(const FutureTick& tick)
{
    if (!qdb_sender) return;

    /* 1. 攒行数到 1w 再真正构造 buffer，避免频繁 new_buffer */
    qdb_rows_++;

    /* 2. 填一行：tick,instrument=IF2409 price=3800,volume=100 1690000000000000000 */
    qdb_buffer.table(tick.instrument)
        .column("price", tick.price)
        .column("pre_settle_price", tick.pre_settle_price)
        .column("pre_close_price", tick.pre_close_price)
        .column("pre_oi", tick.pre_oi)
        .column("open_price", tick.open_price)
        .column("highest_price", tick.highest_price)
        .column("lowest_price", tick.lowest_price)
        .column("volume", static_cast<int64_t>(tick.volume))
        .column("turnover", tick.turnover)
        .column("open_interest", tick.open_interest)
        .column("bid_price1", tick.bid_price1)
        .column("bid_volume1", static_cast<int64_t>(tick.bid_volume1))
        .column("ask_price1", tick.ask_price1)
        .column("ask_volume1", static_cast<int64_t>(tick.ask_volume1))
        .column("bid_price2", tick.bid_price2)
        .column("bid_volume2", static_cast<int64_t>(tick.bid_volume2))
        .column("ask_price2", tick.ask_price2)
        .column("ask_volume2", static_cast<int64_t>(tick.ask_volume2))
        .column("bid_price3", tick.bid_price3)
        .column("bid_volume3", static_cast<int64_t>(tick.bid_volume3))
        .column("ask_price3", tick.ask_price3)
        .column("ask_volume3", static_cast<int64_t>(tick.ask_volume3))
        .column("bid_price4", tick.bid_price4)
        .column("bid_volume4", static_cast<int64_t>(tick.bid_volume4))
        .column("ask_price4", tick.ask_price4)
        .column("ask_volume4", static_cast<int64_t>(tick.ask_volume4))
        .column("bid_price5", tick.bid_price5)
        .column("bid_volume5", static_cast<int64_t>(tick.bid_volume5))
        .column("ask_price5", tick.ask_price5)
        .column("ask_volume5", static_cast<int64_t>(tick.ask_volume5))
        .at(questdb::ingress::timestamp_nanos{ tick.ts_ns });

    if (qdb_rows_ >= 10000) flush_ilp();
}

void QuestDBStore::flush_ilp()
{
    if (!qdb_sender || qdb_buffer.row_count() == 0) return;

    try
    {
        // 官方 API：发送并清空
        qdb_sender->flush(qdb_buffer);
        spdlog::debug("Flushed {} rows to QuestDB ILP", qdb_rows_);
    }
    catch (const std::exception& e) {
        spdlog::error("ILP flush failed: {}", e.what());
    }

    qdb_rows_ = 0;
    /* buffer 已被 flush 清空，可继续复用 */
}

/* -------------------- PostgreSQL 写入部分 -------------------- */
void QuestDBStore::write_pg(const FutureTick& tick)
{
    pg_tx_->exec_params(
        "INSERT INTO $1(ts_ns,price,volume,open_interest,bid1,ask1) "
        "VALUES ($2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12,$13,$14,$15,$16,$17,$18,$19,$20,$21,$22,$23,$24,$25,$26,$27,$28,$29,$30,$31,$32)",
        tick.instrument,
        static_cast<long long>(tick.ts_ns), tick.price,tick.pre_settle_price,tick.pre_close_price,
        tick.pre_oi,tick.open_price,tick.highest_price, tick.lowest_price,
        static_cast<long long>(tick.volume), static_cast<long long>(tick.turnover),tick.open_interest,
        tick.bid_price1, tick.bid_volume1, tick.ask_price1, tick.ask_volume1,
        tick.bid_price2, tick.bid_volume2, tick.ask_price2, tick.ask_volume2,
        tick.bid_price3, tick.bid_volume3, tick.ask_price3, tick.ask_volume3,
        tick.bid_price4, tick.bid_volume4, tick.ask_price4, tick.ask_volume4,
        tick.bid_price5, tick.bid_volume5, tick.ask_price5, tick.ask_volume5
    );

    ++pg_rows_;
    if (pg_rows_ >= 10000) flush_pg();

    try {
        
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

// -------------------------- 实现 --------------------------
std::vector<FutureTick>
QuestDBStore::read(std::string_view instrument, int64_t start_ns, int64_t end_ns)
{
    std::vector<FutureTick> out;
    if (!pg_conn_ || !pg_conn_->is_open())
        return out;

    try
    {
        pqxx::work tx(*pg_conn_);

        // 22 个字段一次拉齐，顺序与 FutureTick 成员保持一致
        const std::string sql = std::format(
            "SELECT ts, instrument, price, pre_settle_price, pre_close_price, "
            "       pre_oi, open_price, highest_price, lowest_price, "
            "       volume, turnover, open_interest, "
            "       bid1,  bid_vol1, ask1,  ask_vol1, "
            "       bid2,  bid_vol2, ask2,  ask_vol2, "
            "       bid3,  bid_vol3, ask3,  ask_vol3, "
            "       bid4,  bid_vol4, ask4,  ask_vol4, "
            "       bid5,  bid_vol5, ask5,  ask_vol5 "
            "FROM tick "
            "WHERE instrument = {} "
            "  AND ts >= $1 "
            "  AND ts <  $2 "
            "ORDER BY ts ASC",
            tx.quote(instrument));   // 防注入

        auto res = tx.exec_params(sql, start_ns, end_ns);

        out.reserve(res.size());     // 提前分配
        for (const auto& row : res)
        {
            FutureTick t;
            t.ts_ns = row[0].as<int64_t>();
            t.instrument = row[1].as<std::string>();
            t.price = row[2].as<double>();
            t.pre_settle_price = row[3].as<double>();
            t.pre_close_price = row[4].as<double>();
            t.pre_oi = row[5].as<double>();
            t.open_price = row[6].as<double>(0.0);   // NULL->0
            t.highest_price = row[7].as<double>(0.0);
            t.lowest_price = row[8].as<double>(0.0);
            t.volume = row[9].as<int64_t>();
            t.turnover = row[10].as<int64_t>();
            t.open_interest = row[11].as<double>();
            t.bid_price1 = row[12].as<double>();
            t.bid_volume1 = row[13].as<int>();
            t.ask_price1 = row[14].as<double>();
            t.ask_volume1 = row[15].as<int>();
            t.bid_price2 = row[16].as<double>();
            t.bid_volume2 = row[17].as<int>();
            t.ask_price2 = row[18].as<double>();
            t.ask_volume2 = row[19].as<int>();
            t.bid_price3 = row[20].as<double>();
            t.bid_volume3 = row[21].as<int>();
            t.ask_price3 = row[22].as<double>();
            t.ask_volume3 = row[23].as<int>();
            t.bid_price4 = row[24].as<double>();
            t.bid_volume4 = row[25].as<int>();
            t.ask_price4 = row[26].as<double>();
            t.ask_volume4 = row[27].as<int>();
            t.bid_price5 = row[28].as<double>();
            t.bid_volume5 = row[29].as<int>();
            t.ask_price5 = row[30].as<double>();
            t.ask_volume5 = row[31].as<int>();
            out.emplace_back(std::move(t));
        }
        tx.commit();
    }
    catch (const std::exception& e)
    {
        spdlog::error("QuestDBStore::read failed: {}", e.what());
    }
    return out;
}
