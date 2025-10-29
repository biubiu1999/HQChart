
#pragma once
#include "QuestDBStore.h"

#include <spdlog/spdlog.h>
#include <pqxx/params>

#include <format>

using namespace std::chrono_literals;

QuestDBStore::QuestDBStore(std::string_view ilp_addr, std::string_view pg_conn)
    : qdb_addr(ilp_addr)
    , pg_addr(pg_conn)
    , qdb_sender(std::make_unique<qdb::line_sender>(qdb::opts{ qdb::protocol::tcp, qdb_addr, 9009 }))
    , qdb_buffer(qdb_sender->new_buffer(64 * 1024))
    , qdb_rows(0)
    , m_queue(65536)
    , m_running(false)
{
    InitPgSql();
}

QuestDBStore::~QuestDBStore() 
{ 
    stop();
}

void QuestDBStore::InitPgSql()
{
    /*---------- 1. 建连 ----------*/
    try {
        pg_conn = std::make_unique<pqxx::connection>(pg_addr);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("PostgreSQL connection failed: {}", e.what());
        throw;
    }

    /*---------- 2. 探活 ----------*/
    try {
        // 最轻量级探活；如只想验证表存在，可换 TableExists() 函数
        pqxx::work w(*pg_conn);
        w.exec0("SELECT 1 FROM information_schema.tables LIMIT 0");
        w.commit();
        SPDLOG_INFO("PostgreSQL connected successfully (host={})", pg_conn->hostname());
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("PostgreSQL health-check failed: {}", e.what());
        throw;
    }
}

void QuestDBStore::start()
{
    m_running = true;

    /* ---------- 3. 启动落盘线程 ---------- */
    m_thread = std::thread([this]
        {
            FutureTick tick;
            while (m_running)
            {
                while (m_queue.Pop(tick)) write_ilp(tick);
                std::this_thread::sleep_for(1ms);
            }
            while (m_queue.Pop(tick)) write_pg(tick);
            flush_ilp();
        });

    SPDLOG_INFO("QuestDBStore started");
}

void QuestDBStore::stop()
{
    m_running = false;
    if (m_thread.joinable())
        m_thread.join();

    flush_ilp();

    if (qdb_sender)
        qdb_sender->close();

    SPDLOG_INFO("QuestDBStore stopped");
}

/* -------------------- 写接口 -------------------- */
void QuestDBStore::write(const FutureTick& tick)
{
    if (!m_queue.Push(tick))   // 降级 PG
        SPDLOG_WARN("Store queue full, drop tick");
}

/* -------------------- ILP 部分 -------------------- */
void QuestDBStore::write_ilp(const FutureTick& tick)
{
    if (!qdb_sender) return;

    try
    {
        /* 1. 攒行数到 100 再真正构造 buffer，避免频繁 new_buffer */
        qdb_rows++;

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
            .column("aver_price", tick.aver_price)
            .at(questdb::ingress::timestamp_nanos{ tick.ts_ns });

        if (qdb_rows >= 100) flush_ilp();
    }
    catch (const questdb::ingress::line_sender_error& e)
    {
        SPDLOG_ERROR("QuestDB line_sender_error: code={} what={}", static_cast<int>(e.code()), e.what());
        // 根据需要：回退 marker / 清理 buffer / 标记 sender 需重连等
        // 例如：qdb_buffer.clear(); 或 qdb_sender->close() 等（视错误而定）
    }
    catch (const std::exception& e)
    {
        SPDLOG_ERROR("QuestDB write_ilp unexpected exception: {}", e.what());
    }
    catch (...)
    {
        SPDLOG_ERROR("QuestDB write_ilp unknown exception");
    }
}

void QuestDBStore::flush_ilp()
{
    if (!qdb_sender || qdb_buffer.row_count() == 0) return;

    try
    {
        // 官方 API：发送并清空
        qdb_sender->flush(qdb_buffer);
        SPDLOG_DEBUG("Flushed {} rows to QuestDB ILP", qdb_rows);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("ILP flush failed: {}", e.what());
    }

    qdb_rows = 0;
}

/* -------------------- PostgreSQL 写入部分 -------------------- */
void QuestDBStore::write_pg(const FutureTick& tick)
{
    pqxx::work w(*pg_conn);
    try {
        w.exec_params(
            "INSERT INTO $1(ts_ns,price,volume,open_interest,bid1,ask1) "
            "VALUES ($2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12,$13,$14,$15,$16,$17,$18,$19,$20,$21,$22,$23,$24,$25,$26,$27,$28,$29,$30,$31,$32,$33)",
            tick.instrument,
            static_cast<long long>(tick.ts_ns), tick.price, tick.pre_settle_price, tick.pre_close_price,
            tick.pre_oi, tick.open_price, tick.highest_price, tick.lowest_price,
            static_cast<long long>(tick.volume), static_cast<long long>(tick.turnover), tick.open_interest,
            tick.bid_price1, tick.bid_volume1, tick.ask_price1, tick.ask_volume1,
            tick.bid_price2, tick.bid_volume2, tick.ask_price2, tick.ask_volume2,
            tick.bid_price3, tick.bid_volume3, tick.ask_price3, tick.ask_volume3,
            tick.bid_price4, tick.bid_volume4, tick.ask_price4, tick.ask_volume4,
            tick.bid_price5, tick.bid_volume5, tick.ask_price5, tick.ask_volume5,
            tick.aver_price
        );
        w.commit();
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("PG write failed: {}, tick dropped", e.what());
        w.abort();
    }
}

// -------------------------- 实现 --------------------------
std::vector<FutureTick>
QuestDBStore::read(std::string_view instrument, int64_t start_ns, int64_t end_ns)
{
    std::vector<FutureTick> out;
    if (!pg_conn || !pg_conn->is_open())
        return out;

    try
    {
        pqxx::work tx(*pg_conn);

        // 22 个字段一次拉齐，顺序与 FutureTick 成员保持一致
        const std::string sql = std::format(
            "SELECT ts, instrument, price, pre_settle_price, pre_close_price, "
            "       pre_oi, open_price, highest_price, lowest_price, "
            "       volume, turnover, open_interest, "
            "       bid1,  bid_vol1, ask1,  ask_vol1, "
            "       bid2,  bid_vol2, ask2,  ask_vol2, "
            "       bid3,  bid_vol3, ask3,  ask_vol3, "
            "       bid4,  bid_vol4, ask4,  ask_vol4, "
            "       bid5,  bid_vol5, ask5,  ask_vol5, aver_price"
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
            t.aver_price = row[33].as<double>();
            out.emplace_back(std::move(t));
        }
        tx.commit();
    }
    catch (const std::exception& e)
    {
        SPDLOG_ERROR("QuestDBStore::read failed: {}", e.what());
    }
    return out;
}
