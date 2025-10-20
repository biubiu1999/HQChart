// datastore/QuestDBStore.h
#pragma once
#include "DataStore.h"
#include <line_sender.hpp>
#include <pqxx/pqxx>
#include <thread>
#include <atomic>
#include <vector>

class QuestDBStore : public DataStore {
public:
    QuestDBStore(std::string_view ilp_addr, std::string_view pg_conn);
    ~QuestDBStore() override;
    void start() override;
    void stop()  override;
    void write(const CleanTick& tick) override;
    std::vector<CleanTick> read(std::string_view instrument,
        int64_t start_ns,
        int64_t end_ns) override;
private:
    void write_ilp(const CleanTick& tick);
    void write_pg(const CleanTick& tick);
    void flush_ilp();
    void flush_pg();

    // 参数
    std::string ilp_addr_;
    std::string pg_conn_;

    // QuestDB
    std::unique_ptr<questdb::ilp::line_sender> ilp_sender_;
    std::string ilp_buffer_;
    size_t      ilp_rows_ = 0;

    // PostgreSQL
    std::unique_ptr<pqxx::connection> pg_conn_;
    std::unique_ptr<pqxx::work>       pg_tx_;
    size_t                            pg_rows_ = 0;

    // 线程
    std::thread worker_;
    std::atomic<bool> running_{ false };
    SpscQueue<CleanTick> queue_;      // 单生产者单消费者
};
