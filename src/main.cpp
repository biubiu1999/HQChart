#pragma once

#include "CTPMdApi.h"
#include "MarketData.h"
#include "OrderManager.h"
#include "TradeEngine.h"
#include "BacktestEngine.h"
#include "Strategy.h"
#include "RiskManager.h"
#include "Config.h"

#include <memory>
#include <iostream>

int main()
{
    // 实例化各模块（此处为伪代码，需补充具体实现）
    std::shared_ptr<Config> cfg = std::make_shared<Config>();
    std::shared_ptr<MarketData> marketData = std::make_shared<MarketData>();
    std::shared_ptr<OrderManager> orderManager = std::make_shared<OrderManager>();
    std::shared_ptr<RiskManager> riskManager = std::make_shared<RiskManager>();
    std::unique_ptr<Strategy> strategy = std::make_unique<Strategy>();

    std::unique_ptr<TradeEngine> engine = std::make_unique<TradeEngine>();
    engine->setConfig(cfg);
    engine->start();

    std::unique_ptr<BacktestEngine> backtest = std::make_unique<BacktestEngine>();

    backtest->runBacktest(*strategy);

    std::cout << "交易系统启动完成" << std::endl;

    while (true) { /* ... */ }
    return 0;
}