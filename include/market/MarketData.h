#pragma once
#include "DataStore.h"
#include "SpscQueue.h"
#include "ThostFtdcUserApiStruct.h"
#include "MarketDataMessage.h"

#include <memory>
#include <thread>
#include <atomic>

extern SpscQueue<MdPacket> g_mdQueue;   // 声明对象

class MarketData {
public:
    explicit MarketData(std::unique_ptr<DataStore> store);
    ~MarketData();

    void start();      // 启动工作线程
    void stop();       // 优雅停止

private:
    void worker();     // 消费线程
    void on_depth(const CThostFtdcDepthMarketDataField& d); // 清洗+落地
    // 转换数据结构
    void Transform(const CThostFtdcDepthMarketDataField& d, FutureTick& tick);
    // 拼接ns时间戳
    void ConcatenateTimeNs(const char* date, const char* time, const char* milsec);

    struct Impl;
    std::unique_ptr<Impl> pImpl;
};