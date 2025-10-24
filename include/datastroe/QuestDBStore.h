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

class QuestDBStore : public DataStore {
public:
    QuestDBStore() = default;
    QuestDBStore(std::string_view ilp_addr, std::string_view pg_conn);
    ~QuestDBStore() override;
    void start() override;
    void stop()  override;
    void write(const FutureTick& tick) override;
    std::vector<FutureTick> read(std::string_view instrument,
        int64_t start_ns,
        int64_t end_ns) override;
private:
    void write_ilp(const FutureTick& tick);
    void write_pg(const FutureTick& tick);
    void flush_ilp();
    void flush_pg();

    // 参数
    std::string ilp_addr_;
    std::string pg_conn_str_;

    // QuestDB
    std::unique_ptr<qdb::line_sender> qdb_sender;
    qdb::line_sender_buffer qdb_buffer;
    size_t      qdb_rows_ = 0;

    // PostgreSQL
    std::unique_ptr<pqxx::connection> pg_conn_;
    std::unique_ptr<pqxx::work>       pg_tx_;
    size_t                            pg_rows_ = 0;

    // 线程
    std::thread worker_;
    std::atomic<bool> running_{ false };
    SpscQueue<FutureTick> queue_;      // 单生产者单消费者
};
