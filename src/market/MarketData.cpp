#include "MarketData.h"
#include "MarketDataMessage.h"

#include <spdlog/spdlog.h>
#include <chrono>

extern SpscQueue<MdPacket> g_mdQueue;   // 定义在 CTPMdApi.cpp

struct MarketData::Impl {
    std::unique_ptr<DataStore> store;
    std::thread th;
    std::atomic<bool> running{ false };
};

MarketData::MarketData(std::unique_ptr<DataStore> s)
    : pImpl(std::make_unique<Impl>()) {
    pImpl->store = std::move(s);
}

MarketData::~MarketData() { stop(); }

void MarketData::start() {
    pImpl->running = true;
    pImpl->store->start();
    pImpl->th = std::thread(&MarketData::worker, this);
    spdlog::info("MarketData started");
}

void MarketData::stop() {
    pImpl->running = false;
    if (pImpl->th.joinable()) pImpl->th.join();
    pImpl->store->stop();
    spdlog::info("MarketData stopped");
}

void MarketData::worker() {
    MdPacket pkt;
    while (pImpl->running) {
        while (g_mdQueue.Pop(pkt)) {
            if (pkt.type == MdPacket::DEPTH) on_depth(pkt.data);
        }
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    /* 把剩余数据消费完 */
    while (g_mdQueue.Pop(pkt))
        if (pkt.type == MdPacket::DEPTH) on_depth(pkt.data);
}

void MarketData::on_depth(const CThostFtdcDepthMarketDataField& d) {
    /* 1. 清洗：过滤无效价量 */
    if (d.LastPrice <= 0.0 || d.Volume < 0) {
        spdlog::warn("Invalid tick {} price={} volume={}",
            d.InstrumentID, d.LastPrice, d.Volume);
        return;
    }

    /* 2. 构造 CleanTick */
    CleanTick t;
    t.ts_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch())
        .count();
    t.instrument = d.InstrumentID;
    t.price = d.LastPrice;
    t.volume = d.Volume;
    t.open_interest = d.OpenInterest;
    t.bid1 = d.BidPrice1;
    t.ask1 = d.AskPrice1;

    /* 3. 落盘 */
    pImpl->store->write(t);
}
