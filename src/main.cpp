#pragma once

#include "CtpMdApiWrapper.h"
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
    CtpMdApiWrapper mdApi("md_flow");
    mdApi.SetOnTick([](const CThostFtdcDepthMarketDataField* tick)
    {
        std::cout << "Tick: " << tick->InstrumentID << " LastPrice: " << tick->LastPrice << std::endl;
    });

    auto cfg = new Config();
    mdApi.Init();
    string addr = "tcp://" + cfg->GetActivaIP() + ":" + cfg->GetTrickPort();
    mdApi.Login(cfg->GetBrokerID(), cfg->GetUserID(), cfg->GetPassword(), addr);
    mdApi.Subscribe({"AU2512", "SC2511"});

    // ʵ������ģ�飨�˴�Ϊα���룬�貹�����ʵ�֣�
    std::shared_ptr<MarketData> marketData = std::make_shared<MarketData>();
    std::shared_ptr<OrderManager> orderManager = std::make_shared<OrderManager>();
    std::shared_ptr<RiskManager> riskManager = std::make_shared<RiskManager>();
    std::unique_ptr<Strategy> strategy = std::make_unique<Strategy>();

    TradeEngine engine(marketData, orderManager);
    engine.start();

    BacktestEngine backtest;
    backtest.runBacktest(*strategy);

    std::cout << "����ϵͳ�������" << std::endl;
    // ��ѭ��...root = true

[*]
charset = utf-8
    while (true) { /* ... */ }
    return 0;
}