#include "MarketData.h"

#include "Strategy.h"
#include "OrderManager.h"
#include "RiskManager.h"

#include <spdlog/spdlog.h>
#include <chrono>

SpscQueue<MdPacket> g_mdQueue{ 1 << 20 };

struct MarketData::Impl {
    std::unique_ptr<DataStore> store;
    std::thread th;
    std::atomic<bool> running{ false };
    std::shared_ptr<Strategy> strategy;
    std::shared_ptr<OrderManager> orderManager;
    std::shared_ptr<RiskManager> riskManager;
};

MarketData::MarketData(std::unique_ptr<DataStore> s)
    : pImpl(std::make_unique<Impl>()) {
    pImpl->store = std::move(s);
}

MarketData::~MarketData() { stop(); }

void MarketData::setStrategy(std::shared_ptr<Strategy> s)
{
    pImpl->strategy = s;
}

void MarketData::setOrderManager(std::shared_ptr<OrderManager> om)
{
    pImpl->orderManager = om;
}

void MarketData::setRiskManager(std::shared_ptr<RiskManager> rm)
{
    pImpl->riskManager = rm;
}

void MarketData::start()
{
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
    Transform(d, tick);

    /* 3. 落盘 */
    pImpl->store->write(tick);

    /* 4. 调度策略 */
    if (pImpl->strategy) {
        pImpl->strategy->onTick(tick.instrument, tick.price);
    }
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
    tick.ask_volume1 = d.AskVolume1;
}

// 拼接ns时间戳
void MarketData::ConcatenateTimeNs(const char* date, const char* time, const char* milsec)
{
    // 保留：若需从交易所字段拼时间戳，可实现此处
}
