#include "MarketData.h"

#include "Strategy.h"
#include "OrderManager.h"
#include "RiskManager.h"
#include "KlineBuilder.h"

#include <spdlog/spdlog.h>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <cmath>        // std::isfinite
#include <cfloat>       // DBL_MAX
#include <limits>

SpscQueue<MdPacket> g_mdQueue{ 1 << 20 };

struct MarketData::Impl
{
    // 工具：把 BCD 格式的日期/时间转 int
    inline int Bcd2int(const char* s, int len);
    // 数据规范化
    inline double NormalizePrice(double raw);
    // 安全转换 int，防止负数或零
    inline int SafeInt(int v, int def = 0);

    // 消费线程
    void Worker();
    // 启动
    void Start();
    // 拼接ns时间戳
    int64_t ConcatenateTimeNs(const char* date, const char* time, const int milsec);
    // 清洗+落地
    void OnDepth(const CThostFtdcDepthMarketDataField& d);
    // 收到合约信息
    void RecvInstrumentInfo(const CThostFtdcInstrumentField& info);
    // 转换数据结构
    void Transform(const CThostFtdcDepthMarketDataField& d, FutureTick& tick);

    std::unique_ptr<DataStore> m_store;
    std::thread m_th;
    std::atomic<bool> m_running{ false };
    std::shared_ptr<Strategy> m_strategy;
    std::shared_ptr<OrderManager> m_orderManager;
    std::shared_ptr<RiskManager> m_riskManager;
    std::shared_ptr<KlineBuilder> m_kbuilder = std::make_shared<KlineBuilder>(1000);
    std::unordered_map<std::string, InstrCoreInfo> m_instruments;
};

// 工具：把 BCD 格式的日期/时间转 int
inline int MarketData::Impl::Bcd2int(const char* s, int len)
{
    int val = 0;
    for (int i = 0; i < len; ++i) val = val * 10 + (s[i] - '0');
    return val;
}

// 数据规范化
inline double MarketData::Impl::NormalizePrice(double raw)
{
    // 1. CTP 无效价
    if (raw == DBL_MAX)          // 1.7976931348623157e+308
        return 0.0;

    // 2. 非有限数（NaN、±∞）
    if (!std::isfinite(raw))
        return 0.0;

    // 3. 负数
    if (raw < 0.0)
        return 0.0;

    // 4. 过滤接近 0 的极小正数
    constexpr double MIN_VALID = 1.0e-6;
    if (raw < MIN_VALID)
        return 0.0;

    return raw;
}

// 安全转换 int，防止负数或零
inline int MarketData::Impl::SafeInt(int v, int def)
{
    return v <= 0 ? def : v;
}

// 消费线程
void MarketData::Impl::Worker()
{
    MdPacket pkt;
    while (m_running)
    {
        while (g_mdQueue.Pop(pkt))
        {
            if (pkt.type == MdPacket::DEPTH) OnDepth(pkt.data);
        }
        std::this_thread::sleep_for(std::chrono::microseconds(1));
    }
    /* 把剩余数据消费完 */
    while (g_mdQueue.Pop(pkt))
        if (pkt.type == MdPacket::DEPTH) OnDepth(pkt.data);
}

void MarketData::Impl::Start()
{
    m_running = true;
    m_store->start();
    m_th = std::thread(&MarketData::Impl::Worker, this);
    SPDLOG_INFO("MarketData started");
}

// 拼接ns时间戳 输入一定为合法长度，date="20251024" time="22:30:05" milsec="500"
int64_t MarketData::Impl::ConcatenateTimeNs(const char* date, const char* time, const int milsec)
{
    /* 1. 解析年月日 */
    int y = Bcd2int(date + 0, 4);
    int m = Bcd2int(date + 4, 2);
    int d = Bcd2int(date + 6, 2);

    /* 2. 解析时分秒 */
    int hh = Bcd2int(time + 0, 2);
    int mm = Bcd2int(time + 3, 2);
    int ss = Bcd2int(time + 6, 2);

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

void MarketData::Impl::OnDepth(const CThostFtdcDepthMarketDataField& t)
{
    // 1. 清洗：过滤无效价量
    if (t.LastPrice <= 0.0 || t.Volume < 0) {
        spdlog::warn("Invalid tick {} price={} volume={}",
            t.InstrumentID, t.LastPrice, t.Volume);
        return;
    }

    // 2. 构造 CleanTick
    FutureTick tick;
    Transform(t, tick);

    // 3. 落盘
    m_store->write(tick);

    // 4. 运行策略
    if (m_strategy)
    {
        m_strategy->OnTick(tick.instrument, tick.price);
    }

    if (m_kbuilder)
    {
        m_kbuilder->OnTick(tick);
    }
}

// 数据结构转换
void MarketData::Impl::Transform(const CThostFtdcDepthMarketDataField& d, FutureTick& tick)
{
    tick.ts_ns = ConcatenateTimeNs(d.ActionDay, d.UpdateTime, d.UpdateMillisec);
    tick.instrument = d.InstrumentID;
    tick.price = NormalizePrice(d.LastPrice);
    tick.pre_settle_price = NormalizePrice(d.PreSettlementPrice);   // 昨日结算价
    tick.pre_close_price = NormalizePrice(d.PreClosePrice);         // 昨日收盘价
    tick.pre_oi = d.PreOpenInterest;                // 昨日持仓
    tick.open_price = NormalizePrice(d.OpenPrice);                  // 开盘价
    tick.highest_price = NormalizePrice(d.HighestPrice);            // 最高价
    tick.lowest_price = NormalizePrice(d.LowestPrice);              // 最低价
    tick.volume = d.Volume;                         // 成交量
    tick.turnover = d.Turnover;                     // 成交额
    tick.open_interest = d.OpenInterest;            // 持仓量
    tick.bid_price1 = NormalizePrice(d.BidPrice1);
    tick.bid_volume1 = d.BidVolume1;
    tick.ask_price1 = NormalizePrice(d.AskPrice1);
    tick.ask_volume1 = d.AskVolume1;
    tick.bid_price2 = NormalizePrice(d.BidPrice2);
    tick.bid_volume2 = d.BidVolume2;
    tick.ask_price2 = NormalizePrice(d.AskPrice2);
    tick.ask_volume2 = d.AskVolume2;
    tick.bid_price3 = NormalizePrice(d.BidPrice3);
    tick.bid_volume3 = d.BidVolume3;
    tick.ask_price3 = NormalizePrice(d.AskPrice3);
    tick.ask_volume3 = d.AskVolume3;
    tick.bid_price4 = NormalizePrice(d.BidPrice4);
    tick.bid_volume4 = d.BidVolume4;
    tick.ask_price4 = NormalizePrice(d.AskPrice4);
    tick.ask_volume4 = d.AskVolume4;
    tick.bid_price5 = NormalizePrice(d.BidPrice5);
    tick.bid_volume5 = d.BidVolume5;
    tick.ask_price5 = NormalizePrice(d.AskPrice5);
    tick.ask_volume5 = d.AskVolume5;
    const auto& it = m_instruments.find(tick.instrument);
    if (it != m_instruments.end())
    {
        tick.aver_price = d.AveragePrice/it->second.volumeMultiple;
    }
}

// 合约信息有效数据提取
inline void MarketData::Impl::RecvInstrumentInfo(const CThostFtdcInstrumentField& f)
{
    InstrCoreInfo core;

    core.instrumentID = f.InstrumentID;
    core.exchangeID = f.ExchangeID;
    core.productClass = f.ProductClass;
    core.underlyingID = f.UnderlyingInstrID;
    core.volumeMultiple = SafeInt(f.VolumeMultiple, 1);
    core.priceTick = NormalizePrice(f.PriceTick);
    core.isTrading = f.IsTrading;
    core.maxOrderVolume = SafeInt(f.MaxLimitOrderVolume);
    core.optionType = f.OptionsType;          // 'C'/'P' 或 0
    core.strikePrice = NormalizePrice(f.StrikePrice);
    core.longMarginRatio = f.LongMarginRatio;
    core.shortMarginRatio = f.ShortMarginRatio;
    // core.openFeeByMoney = NormalizePrice(c->OpenRatioByMoney);
    // core.closeFeeByMoney = NormalizePrice(c->CloseRatioByMoney);
    if (core.productClass == '1')
    {
        SPDLOG_DEBUG("Future {}.{} vm:{} price tick:{:.2f} trading:{}", core.exchangeID.c_str(), core.instrumentID.c_str(), core.volumeMultiple, core.priceTick, core.isTrading);
    }
    else if (core.productClass == '2')
    {
        SPDLOG_DEBUG("Option {}.{} vm:{} price tick:{:.2f} trading:{}", core.exchangeID.c_str(), core.instrumentID.c_str(), core.volumeMultiple, core.priceTick, core.isTrading);
    }

    m_instruments.insert({ core.instrumentID, core });
}


MarketData::MarketData(std::unique_ptr<DataStore> s)
    : d(std::make_unique<Impl>())
{
    d->m_store = std::move(s);
}

MarketData::~MarketData() 
{
    stop();
}

void MarketData::setStrategy(std::shared_ptr<Strategy> s)
{
    d->m_strategy = s;
}

void MarketData::setOrderManager(std::shared_ptr<OrderManager> om)
{
    d->m_orderManager = om;
}

void MarketData::setRiskManager(std::shared_ptr<RiskManager> rm)
{
    d->m_riskManager = rm;
}

void MarketData::start()
{
    d->Start();
}

void MarketData::stop() {
    d->m_running = false;
    if (d->m_th.joinable()) d->m_th.join();
    d->m_store->stop();
    SPDLOG_INFO("MarketData stopped");
}

void MarketData::OnQryInstrument(const CThostFtdcInstrumentField& info)
{
    d->RecvInstrumentInfo(info);
}
