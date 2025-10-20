// marketdata/MarketData.h
#pragma once
#include "CleanTick.h"
#include "DataStore.h"
#include "SpscQueue.h"
#include <memory>
#include <thread>
#include <atomic>

class MarketData {
public:
    explicit MarketData(std::unique_ptr<DataStore> store);
    ~MarketData();
    void start();
    void stop();
private:
    void worker();
    void on_depth(const CThostFtdcDepthMarketDataField& d);
    struct Impl;
    std::unique_ptr<Impl> pImpl;
};