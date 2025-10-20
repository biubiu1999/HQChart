// datastore/QuestDBStore.cpp
#include "QuestDBStore.h"
#include <spdlog/spdlog.h>
#include <fmt/format.h>

using namespace std::chrono_literals;

QuestDBStore::QuestDBStore(std::string_view ilp_addr,
    std::string_view pg_conn)
    : ilp_addr_(ilp_addr), pg_conn_str_(pg_conn), queue_(65536) {
}

QuestDBStore::~QuestDBStore() { stop(); }

void QuestDBStore::start() {
    running_ = true;

    /* ---------- 1. 初始化 QuestDB ILP ---------- */
    try {
        // 用官方提供的静态工厂：opts::from_conf 或 opts + line_sender
        questdb::ingress::opts opt{ questdb::ingress::protocol::tcp,
                                   ilp_addr_,
                                   9009 };       // 9009 是默认 ILP 端口
        ilp_sender_ = std::make_unique<questdb::ingress::line_sender>(opt);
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
    worker_ = std::thread([this] {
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

void QuestDBStore::stop() {
    running_ = false;
    if (worker_.joinable()) worker_.join();
    flush_ilp();
    flush_pg();
    if (ilp_sender_) ilp_sender_->close();
    spdlog::info("QuestDBStore stopped");
}

/* -------------------- 写接口 -------------------- */
void QuestDBStore::write(const CleanTick& tick) {
    write_ilp(tick);          // 高速 ILP
    if (!queue_.Push(tick))   // 降级 PG
        spdlog::warn("Store queue full, drop tick");
}

/* -------------------- ILP 部分 -------------------- */
void QuestDBStore::write_ilp(const CleanTick& tick) {
    if (!ilp_sender_) return;
    // 构造 ILP 行：tick,instrument=IF2409 price=3800,volume=100 1690000000000000000
    fmt::format_to(std::back_inserter(ilp_buffer_),
        "tick,instrument={} price={},volume={},open_interest={},"
        "bid1={},ask1={} {}\n",
        tick.instrument,
        tick.price,
        tick.volume,
        tick.open_interest,
        tick.bid1,
        tick.ask1,
        tick.ts_ns);
    ++ilp_rows_;
    if (ilp_rows_ >= 10000) flush_ilp();
}

void QuestDBStore::flush_ilp() {
    if (!ilp_sender_ || ilp_buffer_.empty()) return;
    try {
        // 官方 API：直接塞原始字节即可
        ilp_sender_->buffer(ilp_buffer_.data(), ilp_buffer_.size());
        ilp_sender_->flush();
        spdlog::debug("Flushed {} rows to QuestDB ILP", ilp_rows_);
    }
    catch (const std::exception& e) {
        spdlog::error("ILP flush failed: {}", e.what());
        // 数据已同时在 PG 端，无需额外处理
    }
    ilp_buffer_.clear();
    ilp_rows_ = 0;
}

/* -------------------- PostgreSQL 部分 -------------------- */
void QuestDBStore::write_pg(const CleanTick& tick) {
    try {
        pg_tx_->exec0(
            "INSERT INTO tick(ts,instrument,price,volume,open_interest,bid1,ask1) "
            "VALUES ($1,$2,$3,$4,$5,$6,$7)",
            std::chrono::system_clock::time_point{ std::chrono::nanoseconds{tick.ts_ns} },
            tick.instrument,
            tick.price,
            tick.volume,
            tick.open_interest,
            tick.bid1,
            tick.ask1);
        ++pg_rows_;
        if (pg_rows_ >= 10000) flush_pg();
    }
    catch (const std::exception& e) {
        spdlog::error("PG write failed: {}", e.what());
    }
}

void QuestDBStore::flush_pg() {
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
QuestDBStore::read(std::string_view instrument,
    int64_t start_ns,
    int64_t end_ns) {
    std::vector<CleanTick> out;
    if (!pg_conn_) return out;
    try {
        pqxx::work tx(*pg_conn_);
        auto sql = fmt::format(
            "SELECT ts,price,volume,open_interest,bid1,ask1 "
            "FROM tick "
            "WHERE instrument = {} "
            "  AND ts >= $1 "
            "  AND ts <  $2 "
            "ORDER BY ts;",
            tx.quote(instrument));          // 防注入
        auto start_tp = std::chrono::system_clock::time_point{ std::chrono::nanoseconds{start_ns} };
        auto end_tp = std::chrono::system_clock::time_point{ std::chrono::nanoseconds{end_ns} };
        auto res = tx.exec_params(sql, start_tp, end_tp);
        for (const auto& row : res) {
            CleanTick t;
            t.ts_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                row[0].as<std::chrono::system_clock::time_point>().time_since_epoch())
                .count();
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