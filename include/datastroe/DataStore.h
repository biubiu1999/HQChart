// datastore/DataStore.h
#pragma once
#include "MarketDataMessage.h"

#include <vector>
#include <memory>

class DataStore
{
public:
    virtual ~DataStore() = default;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void write(const FutureTick& tick) = 0;          // 实时写
    virtual std::vector<FutureTick> read(std::string_view instrument,
        int64_t start_ns,
        int64_t end_ns) = 0; // 回测读
};

// 工厂函数
std::unique_ptr<DataStore> create_questdb_store(std::string_view ilp_addr,
    std::string_view pg_conn);