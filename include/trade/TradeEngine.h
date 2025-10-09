#pragma once
#include "MarketData.h"
#include "OrderManager.h"
#include <memory>

class TradeEngine
{
public:
    TradeEngine(std::shared_ptr<MarketData> md, std::shared_ptr<OrderManager> om);
    void start();
private:
    std::shared_ptr<MarketData> marketData_;
    std::shared_ptr<OrderManager> orderManager_;

};