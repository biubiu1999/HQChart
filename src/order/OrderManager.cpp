#include "OrderManager.h"

#include <spdlog/spdlog.h>

// 可扩展为CTP交易API实现

OrderManager::OrderManager()
{
}

OrderManager::~OrderManager()
{
}

void OrderManager::sendOrder(const Order& order)
{
    spdlog::info("OrderManager::sendOrder: instrument={}, price={}, volume={}, direction={}\n",
        order.instrument, order.price, order.volume, order.direction);
}

void OrderManager::cancelOrder(int orderId)
{
    spdlog::info("OrderManager::cancelOrder: orderId={}\n", orderId);
}