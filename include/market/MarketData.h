// MarketData.h
#pragma once
#include <memory>
#include <thread>
#include <atomic>
#include "MarketDataMessage.h"

class MarketData {
public:
    MarketData();
    ~MarketData();
    void Start();                // 启动工作线程
    void Stop();                 // 优雅退出
private:
    void Worker();               // 真正的工作线程函数
    void OnDepth(const CThostFtdcDepthMarketDataField& d); // 清洗+存储
    class Impl;
    std::unique_ptr<Impl> pImpl;
};