// datastore/QuestDBStore.h
#pragma once
#include "DataStore.h"
#include "SpscQueue.h"

#include <questdb/ingress/line_sender.hpp>
#include <pqxx/pqxx>
#include <thread>
#include <atomic>
#include <vector>

namespace qdb = questdb::ingress;

class QuestDBStore : public DataStore
{
public:
    QuestDBStore() = default;
    QuestDBStore(std::string_view ilp_addr, std::string_view pg_conn);
    ~QuestDBStore() override;

    // 初始化PostgreSQL
    void InitPgSql();

    void start() override;
    void stop()  override;
    void write(const FutureTick& tick) override;

    std::vector<FutureTick> read(std::string_view instrument, int64_t start_ns, int64_t end_ns) override;

private:
    void write_ilp(const FutureTick& tick);
    void write_pg(const FutureTick& tick);
    void flush_ilp();

    // 参数
    std::string qdb_addr;
    std::string pg_addr;

    // QuestDB
    std::unique_ptr<qdb::line_sender>   qdb_sender;
    qdb::line_sender_buffer             qdb_buffer;
    size_t                              qdb_rows = 0;

    // PostgreSQL
    std::unique_ptr<pqxx::connection>   pg_conn;

    // 线程
    std::thread                         m_thread;
    std::atomic<bool>                   m_running;
    SpscQueue<FutureTick>               m_queue;      // 单生产者单消费者
};
