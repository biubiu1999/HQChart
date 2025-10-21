// datastore/DataStore.cpp
#include "DataStore.h"
#include "QuestDBStore.h"
#include <memory>

/* 工厂函数：目前只实现 QuestDB 版本，后续可继续加 InfluxDBStore、ClickHouseStore 等 */
std::unique_ptr<DataStore> create_questdb_store(std::string_view ilp_addr,
    std::string_view pg_conn)
{
    return std::make_unique<QuestDBStore>(ilp_addr, pg_conn);
}