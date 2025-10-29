#pragma once

#include "CTPMdApi.h"
#include "MarketData.h"
#include "OrderManager.h"
#include "TradeEngine.h"
#include "BacktestEngine.h"
#include "Strategy.h"
#include "RiskManager.h"
#include "Config.h"
#include "DataStore.h"
#include "log.h"

int main()
{
    init_logger();
    SPDLOG_INFO("----------Hundun trade system start ----------");

    auto store = create_questdb_store("localhost", "postgresql://admin:quest@127.0.0.1:8812/qdb");

    // 实例化各模块
    std::shared_ptr<Config> cfg = std::make_shared<Config>();
    std::shared_ptr<OrderManager> orderManager = std::make_shared<OrderManager>();
    std::shared_ptr<RiskManager> riskManager = std::make_shared<RiskManager>();
    std::shared_ptr<Strategy> strategy = std::make_shared<Strategy>();
    std::shared_ptr<MarketData> marketData = std::make_shared<MarketData>(std::move(store));

    // 互相注入 / 绑定回调
    strategy->SetOrderManager(orderManager);
    strategy->SetRiskManager(riskManager);

    // 当 OrderManager 收到执行回报时，通知 strategy
    orderManager->setExecutionCallback([strategy](int orderId, const std::string& status) {
            if (status == "FILLED") {
                strategy->OnOrderFilled(orderId);
            }
            else {
                SPDLOG_INFO("Order {} status {}", orderId, status);
            }
        });

    marketData->setStrategy(strategy);
    marketData->setOrderManager(orderManager);
    marketData->setRiskManager(riskManager);
    // 启动模块
    marketData->start();

    std::unique_ptr<TradeEngine> engine = std::make_unique<TradeEngine>();
    engine->SetConfig(cfg);
    engine->SetMarketData(marketData);
    engine->Init();

    std::unique_ptr<BacktestEngine> backtest = std::make_unique<BacktestEngine>();

    backtest->runBacktest(*strategy);

    engine->start();
    engine->Join();

    SPDLOG_INFO("----------Hundun trade system finished.----------");
    return 0;
}

