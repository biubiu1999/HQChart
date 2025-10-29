#pragma once
#include "DataStore.h"
#include "SpscQueue.h"
#include "ThostFtdcUserApiStruct.h"
#include "MarketDataMessage.h"

#include <memory>
#include <thread>
#include <atomic>

extern SpscQueue<MdPacket> g_mdQueue;   // 声明对象

class Strategy;
class OrderManager;
class RiskManager;
class MarketData
{
public:
    explicit MarketData(std::unique_ptr<DataStore> store);
    ~MarketData();

    void start();      // 启动工作线程
    void stop();       // 优雅停止

    void setStrategy(std::shared_ptr<Strategy> s);
    void setOrderManager(std::shared_ptr<OrderManager> om);
    void setRiskManager(std::shared_ptr<RiskManager> rm);
    void OnQryInstrument(const CThostFtdcInstrumentField& info);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};