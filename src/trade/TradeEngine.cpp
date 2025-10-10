#include "TradeEngine.h"

TradeEngine::TradeEngine(std::shared_ptr<MarketData> md, std::shared_ptr<OrderManager> om)
    : marketData_(md), orderManager_(om)
{
}

void TradeEngine::start()
{
    // 启动交易主流程
}