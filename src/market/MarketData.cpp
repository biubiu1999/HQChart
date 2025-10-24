#include "MarketData.h"

#include <spdlog/spdlog.h>
#include <chrono>

SpscQueue<MdPacket> g_mdQueue{1<<20};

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
    FutureTick tick;
    
    /* 3. 落盘 */
    pImpl->store->write(tick);
}

// 数据结构转换
void MarketData::Transform(const CThostFtdcDepthMarketDataField& d, FutureTick& tick)
{
    tick.ts_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    tick.instrument = d.InstrumentID;
    tick.price = d.LastPrice;
    tick.pre_settle_price = d.PreSettlementPrice;   // 昨日结算价
    tick.pre_close_price = d.PreClosePrice;         // 昨日收盘价
    tick.pre_oi = d.PreOpenInterest;                // 昨日持仓
    tick.open_price = d.OpenPrice;                  // 开盘价
    tick.highest_price = d.HighestPrice;            // 最高价
    tick.lowest_price = d.LowestPrice;              // 最低价
    tick.volume = d.Volume;                         // 成交量
    tick.turnover = d.Turnover;                     // 成交额
    tick.open_interest = d.OpenInterest;            // 持仓量
    tick.bid_price1 = d.BidPrice1;
    tick.bid_volume1 = d.BidVolume1;
    tick.ask_price1 = d.AskPrice1;
    tick.bid_price1 = d.BidPrice1;

}

// 拼接ns时间戳
void MarketData::ConcatenateTimeNs(const char* date, const char* time, const char* milsec)
{

}