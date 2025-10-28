#include "MarketData.h"

#include "Strategy.h"
#include "OrderManager.h"
#include "RiskManager.h"
#include "KlineBuilder.h"

#include <spdlog/spdlog.h>
#include <chrono>
#include <cstdint>
#include <ctime>


SpscQueue<MdPacket> g_mdQueue{ 1 << 20 };

struct MarketData::Impl
{
    void worker();     // 消费线程
    void on_depth(const CThostFtdcDepthMarketDataField& d); // 清洗+落地
    // 转换数据结构
    void Transform(const CThostFtdcDepthMarketDataField& d, FutureTick& tick);
    // 工具：把 BCD 格式的日期/时间转 int
    inline int bcd2int(const char* s, int len);
    // 拼接ns时间戳
    int64_t ConcatenateTimeNs(const char* date, const char* time, const int milsec);
    // 启动
    void start();


    std::unique_ptr<DataStore> store;
    std::thread th;
    std::atomic<bool> running{ false };
    std::shared_ptr<Strategy> strategy;
    std::shared_ptr<OrderManager> orderManager;
    std::shared_ptr<RiskManager> riskManager;
    std::shared_ptr<KlineBuilder> kbuilder = std::make_shared<KlineBuilder>();
};

void MarketData::Impl::worker()
{
    MdPacket pkt;
    while (running)
    {
        while (g_mdQueue.Pop(pkt)) {
            if (pkt.type == MdPacket::DEPTH) on_depth(pkt.data);
        }
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    /* 把剩余数据消费完 */
    while (g_mdQueue.Pop(pkt))
        if (pkt.type == MdPacket::DEPTH) on_depth(pkt.data);
}

void MarketData::Impl::on_depth(const CThostFtdcDepthMarketDataField& t)
{
    // 1. 清洗：过滤无效价量
    if (t.LastPrice <= 0.0 || t.Volume < 0) {
        SPDLOG_WARN("Invalid tick {} price={} volume={}",
            t.InstrumentID, t.LastPrice, t.Volume);
        return;
    }

    // 2. 构造 CleanTick
    FutureTick tick;
    Transform(t, tick);

    // 3. 落盘
    store->write(tick);

    // 4. 运行策略
    if (strategy)
    {
        strategy->onTick(tick.instrument, tick.price);
    }

    if(kbuilder)
    {
        kbuilder->onTick(tick);
    }
}

// 数据结构转换
void MarketData::Impl::Transform(const CThostFtdcDepthMarketDataField& d, FutureTick& tick)
{
    tick.ts_ns = ConcatenateTimeNs(d.ActionDay, d.UpdateTime, d.UpdateMillisec);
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
    tick.bid_price2 = d.BidPrice2;
    tick.bid_volume2 = d.BidVolume2;
    tick.ask_price2 = d.AskPrice2;
    tick.ask_volume2 = d.AskVolume2;
    tick.bid_price3 = d.BidPrice3;
    tick.bid_volume3 = d.BidVolume3;
    tick.ask_price3 = d.AskPrice3;
    tick.ask_volume3 = d.AskVolume3;
    tick.bid_price4 = d.BidPrice4;
    tick.bid_volume4 = d.BidVolume4;
    tick.ask_price4 = d.AskPrice4;
    tick.ask_volume4 = d.AskVolume4;
    tick.bid_price5 = d.BidPrice5;
    tick.bid_volume5 = d.BidVolume5;
    tick.ask_price5 = d.AskPrice5;
    tick.ask_volume5 = d.AskVolume5;
    tick.aver_price = d.AveragePrice/1000;
}

// 工具：把 BCD 格式的日期/时间转 int
inline int MarketData::Impl::bcd2int(const char* s, int len)
{
    int val = 0;
    for (int i = 0; i < len; ++i) val = val * 10 + (s[i] - '0');
    return val;
}

// 拼接ns时间戳 输入一定为合法长度，date="20251024" time="22:30:05" milsec="500"
int64_t MarketData::Impl::ConcatenateTimeNs(const char* date, const char* time, const int milsec)
{
    /* 1. 解析年月日 */
    int y = bcd2int(date + 0, 4);
    int m = bcd2int(date + 4, 2);
    int d = bcd2int(date + 6, 2);

    /* 2. 解析时分秒 */
    int hh = bcd2int(time + 0, 2);
    int mm = bcd2int(time + 3, 2);
    int ss = bcd2int(time + 6, 2);

    /* 3. 计算从 1970-01-01 到当年 1 月 1 日的天数（含闰年）*/
    static const int daysUntilMonth[13] = { 0,31,59,90,120,151,181,212,243,273,304,334,365 };

    // 计算闰年总数：闰年应在 [1970, y-1] 范围内统计
    int y1 = y - 1;
    // 常数：(1970-1)/4, (1970-1)/100, (1970-1)/400
    constexpr int C4 = 1969 / 4;
    constexpr int C100 = 1969 / 100;
    constexpr int C400 = 1969 / 400;
    int leapDays = (y1 / 4 - C4) - (y1 / 100 - C100) + (y1 / 400 - C400);

    int monthDays = daysUntilMonth[m - 1];
    bool isLeap = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
    if (m > 2 && isLeap) monthDays += 1;

    int dayOffset = (y - 1970) * 365 + leapDays + monthDays + (d - 1);

    int64_t sec = (dayOffset * 24LL + hh) * 3600LL + mm * 60LL + ss - 8 * 3600; // 转 UTC（东八区）

    /* 4. 组合纳秒：毫秒转纳秒 */
    return sec * 1'000'000'000LL + static_cast<int64_t>(milsec) * 1'000'000LL;
}

void MarketData::Impl::start()
{
    running = true;
    store->start();
    th = std::thread(&MarketData::Impl::worker, this);
    SPDLOG_INFO("MarketData started");
}

MarketData::MarketData(std::unique_ptr<DataStore> s)
    : d(std::make_unique<Impl>())
{
    d->store = std::move(s);
}

MarketData::~MarketData() { stop(); }

void MarketData::setStrategy(std::shared_ptr<Strategy> s)
{
    d->strategy = s;
}

void MarketData::setOrderManager(std::shared_ptr<OrderManager> om)
{
    d->orderManager = om;
}

void MarketData::setRiskManager(std::shared_ptr<RiskManager> rm)
{
    d->riskManager = rm;
}

void MarketData::start()
{
    d->start();
}

void MarketData::stop() {
    d->running = false;
    if (d->th.joinable()) d->th.join();
    d->store->stop();
    SPDLOG_INFO("MarketData stopped");
}
