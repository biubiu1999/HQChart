#include "TradeEngine.h"

#include "CTPMdApi.h"
#include "CTPTraderApi.h"
#include "MarketData.h"
#include "OrderManager.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>
#include <string>

using namespace std;

namespace {
    // 全局用于向 OrderManager 转发执行回报的 PUB（OrderManager 通过 sub 订阅此地址）
    zmq::context_t g_report_ctx(1);
    zmq::socket_t g_report_pub{ g_report_ctx, zmq::socket_type::pub };
    bool g_report_inited = false;

    // 简单辅助：把 C 风格字符串安全转换为 string
    inline string safe_str(const char* s) {
        return s ? string(s) : string();
    }

    // 将任意整型/枚举字段转为字符串（容错）
    template<typename T>
    inline std::string to_num_str(const T& v) {
        static_assert(std::is_arithmetic_v<T>,
            "to_num_str: T must be arithmetic (integral/float/enum)");
        std::ostringstream os;
        // +v 对枚举提升为整数，对浮点无影响
        os << +v;
        return os.str();
    }
}

using MsgHandler = function<void(const char* body, size_t bodyLen)>;
class TradeEnginePrivate
{
public:
    TradeEnginePrivate();
    ~TradeEnginePrivate();

public:
    void OnText(const char* msg, const size_t msgLen);
    void OnRspOrderInsert(const char* msg, const size_t msgLen);
    void OnRtnOrder(const char* msg, const size_t msgLen);
    void OnRtnTrade(const char* msg, const size_t msgLen);
    void OnQryOrder(const char* msg, const size_t msgLen);
    void OnQryTrade(const char* msg, const size_t msgLen);
    void OnQryPos(const char* msg, const size_t msgLen);
    void OnQryAccount(const char* msg, const size_t msgLen);
    void OnQryInstrument(const char* msg, const size_t msgLen);
    void OnQryCommission(const char* msg, const size_t msgLen);
    void OnQryMargin(const char* msg, const size_t msgLen);

public:
    shared_ptr<CTPMdApi> m_MdApi;
    shared_ptr<CTPTraderApi> m_TraderApi;

    shared_ptr<Config> m_cfg; 
    shared_ptr<MarketData> m_marketData;
    shared_ptr<OrderManager> m_orderManager;
};

TradeEnginePrivate::TradeEnginePrivate()
    : m_MdApi(make_shared<CTPMdApi>("./flow/"))
    , m_TraderApi(make_shared<CTPTraderApi>("./flow/"))
    , m_cfg(nullptr)
    , m_marketData(nullptr)
    , m_orderManager(nullptr)
{
    // 初始化 report pub 一次性绑定
    if (!g_report_inited) {
        try {
            g_report_pub.bind("tcp://127.0.0.1:5561");
            g_report_inited = true;
            spdlog::info("TradeEngine report publisher bind tcp://127.0.0.1:5561");
        }
        catch (const std::exception& e) {
            spdlog::error("TradeEngine init report publisher failed: {}", e.what());
        }
    }
}

TradeEnginePrivate::~TradeEnginePrivate()
{
}

void TradeEnginePrivate::OnText(const char* msg, const std::size_t msgLen)
{
    std::string_view v(msg, msgLen);

    if (v == "MdFrontConnected")
    {
        if (msgLen != sizeof("MdFrontConnected") - 1) spdlog::warn("收到行情前置连接成功消息，但消息长度不符");

        spdlog::info("TradeEngine::HandleMsg 收到行情前置连接成功消息，开始登录行情服务器");
        m_MdApi->Login();
    }
    else if (v == "MdLoginSuccess")
    {
        if (msgLen != sizeof("MdLoginSuccess") - 1) spdlog::warn("收到行情登录成功消息，但消息长度不符");

        spdlog::info("TradeEngine::HandleMsg 收到行情登录成功消息，开始订阅行情");
        vector<string> instruments = { "au2512", "i2601", "SA601", "IF2512","sc2512" };
        m_MdApi->Subscribe(instruments);
    }
    else if (v == "TraderConnected")
    {
        if (msgLen != sizeof("TraderConnected") - 1) spdlog::warn("收到交易前置连接成功消息，但消息长度不符");

        spdlog::info("TradeEngine::HandleMsg 收到交易前置连接成功消息，开始认证");
        m_TraderApi->Authenticate();
    }
    else if (v == "TraderAuthenticated")
    {
        if (msgLen != sizeof("TraderAuthenticated") - 1) spdlog::warn("收到认证成功消息，但消息长度不符");

        spdlog::info("TradeEngine::HandleMsg 收到认证成功消息，开始登录");
        m_TraderApi->Login();
    }
    else if (v == "TraderLogin")
    {
        if (msgLen != sizeof("TraderLogin") - 1) spdlog::warn("收到交易登录成功消息，但消息长度不符");

        spdlog::info("TradeEngine::HandleMsg 收到交易登录成功消息");
    }
    else
    {
        spdlog::warn("TradeEngine::OnText 未识别文本消息: {}", std::string_view(msg, msgLen));
    }
}

void TradeEnginePrivate::OnRspOrderInsert(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInputOrderField))
    {
        spdlog::error("TradeEngine::OnRspOrderInsert 消息长度不符 expected={} got={}", sizeof(CThostFtdcInputOrderField), msgLen);
        return;
    }

    auto* ptr = reinterpret_cast<const CThostFtdcInputOrderField*>(msg);

    std::string orderRef = safe_str(ptr->OrderRef);
    std::string instr = safe_str(ptr->InstrumentID);
    std::string acct = safe_str(ptr->AccountID);
    std::string priceType = safe_str(&ptr->OrderPriceType);

    spdlog::info("OnRspOrderInsert OrderRef={} Instrument={} Account={} PriceType={}",
        orderRef, instr, acct, priceType);

    // 将回执转发给 OrderManager（约定 OrderRef 为前端 orderId 字符串）
    try {
        std::string report = "REPORT|" + orderRef + "|INSERTED";
        zmq::message_t zm(report.data(), report.size());
        g_report_pub.send(zm, zmq::send_flags::none);
        spdlog::debug("Sent report -> {}", report);
    }
    catch (const std::exception& e) {
        spdlog::error("OnRspOrderInsert send report failed: {}", e.what());
    }
}

void TradeEnginePrivate::OnRtnOrder(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcOrderField))
    {
        spdlog::error("TradeEngine::OnRtnOrder 消息长度不符 expected={} got={}", sizeof(CThostFtdcOrderField), msgLen);
        return;
    }

    auto* ptr = reinterpret_cast<const CThostFtdcOrderField*>(msg);

    std::string orderRef = safe_str(ptr->OrderRef);
    std::string instr = safe_str(ptr->InstrumentID);
    std::string account = safe_str(ptr->AccountID);
    std::string status = to_num_str(ptr->OrderStatus); // 使用数字表示状态，日志可读

    spdlog::info("OnRtnOrder OrderRef={} Instrument={} Account={} Status={} Type={}",
        orderRef, instr, account, status, to_num_str(ptr->OrderType));

    // 转发 Order 状态给 OrderManager（OrderRef 需与前端 orderId 对应）
    try {
        std::string report = "REPORT|" + orderRef + "|ORDER_STATUS:" + status;
        zmq::message_t zm(report.data(), report.size());
        g_report_pub.send(zm, zmq::send_flags::none);
        spdlog::debug("Sent report -> {}", report);
    }
    catch (const std::exception& e) {
        spdlog::error("OnRtnOrder send report failed: {}", e.what());
    }
}

void TradeEnginePrivate::OnRtnTrade(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcTradeField))
    {
        spdlog::error("TradeEngine::OnRtnTrade 消息长度不符 expected={} got={}", sizeof(CThostFtdcTradeField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcTradeField*>(msg);

    std::string orderRef = safe_str(ptr->OrderRef);
    std::string instr = safe_str(ptr->InstrumentID);
    std::string tradeId = safe_str(ptr->TradeID);
    std::string tradeDate = safe_str(ptr->TradeDate);
    std::string tradeTime = safe_str(ptr->TradeTime);

    spdlog::info("OnRtnTrade OrderRef={} TradeID={} Instrument={} Date={} Time={}",
        orderRef, tradeId, instr, tradeDate, tradeTime);

    // 成交回报 -> 通知 OrderManager/策略链路
    try {
        std::string report = "REPORT|" + orderRef + "|FILLED";
        zmq::message_t zm(report.data(), report.size());
        g_report_pub.send(zm, zmq::send_flags::none);
        spdlog::debug("Sent report -> {}", report);
    }
    catch (const std::exception& e) {
        spdlog::error("OnRtnTrade send report failed: {}", e.what());
    }
}

void TradeEnginePrivate::OnQryOrder(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcOrderField))
    {
        spdlog::error("TradeEngine::OnQryOrder 消息长度不符 expected={} got={}", sizeof(CThostFtdcOrderField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcOrderField*>(msg);

    spdlog::debug("OnQryOrder OrderRef={} Instrument={} InsertDate={} InsertTime={} Status={}",
        safe_str(ptr->OrderRef),
        safe_str(ptr->InstrumentID),
        safe_str(ptr->InsertDate),
        safe_str(ptr->InsertTime),
        to_num_str(ptr->OrderStatus));
}

void TradeEnginePrivate::OnQryTrade(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcTradeField))
    {
        spdlog::error("TradeEngine::OnQryTrade 消息长度不符 expected={} got={}", sizeof(CThostFtdcTradeField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcTradeField*>(msg);

    spdlog::debug("OnQryTrade TradeID={} OrderRef={} Instrument={} Date={} Time={}",
        safe_str(ptr->TradeID),
        safe_str(ptr->OrderRef),
        safe_str(ptr->InstrumentID),
        safe_str(ptr->TradeDate),
        safe_str(ptr->TradeTime));
}

void TradeEnginePrivate::OnQryPos(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInvestorPositionField))
    {
        spdlog::error("TradeEngine::OnQryPos 消息长度不符 expected={} got={}", sizeof(CThostFtdcInvestorPositionField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInvestorPositionField*>(msg);

    spdlog::debug("OnQryPos Instrument={} Commission={} ",
        safe_str(ptr->InstrumentID),
        to_num_str(ptr->Commission));
}

void TradeEnginePrivate::OnQryAccount(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcTradingAccountField))
    {
        spdlog::error("TradeEngine::OnQryAccount 消息长度不符 expected={} got={}", sizeof(CThostFtdcTradingAccountField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcTradingAccountField*>(msg);

    spdlog::debug("OnQryAccount AccountID={} CurrMargin={} Commission={} ExchangeMargin={}",
        safe_str(ptr->AccountID),
        to_num_str(ptr->CurrMargin),
        to_num_str(ptr->Commission),
        to_num_str(ptr->ExchangeMargin));
}

void TradeEnginePrivate::OnQryInstrument(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInstrumentField))
    {
        spdlog::error("TradeEngine::OnQryInstrument 消息长度不符 expected={} got={}", sizeof(CThostFtdcInstrumentField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInstrumentField*>(msg);

    spdlog::debug("OnQryInstrument InstrumentID={} ProductID={} Name={}",
        safe_str(ptr->InstrumentID),
        safe_str(ptr->ProductID),
        safe_str(ptr->InstrumentName));
}

void TradeEnginePrivate::OnQryCommission(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInstrumentCommissionRateField))
    {
        spdlog::error("TradeEngine::OnQryCommission 消息长度不符 expected={} got={}", sizeof(CThostFtdcInstrumentCommissionRateField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInstrumentCommissionRateField*>(msg);

    spdlog::debug("OnQryCommission InstrumentID={}", safe_str(ptr->InstrumentID));
}

void TradeEnginePrivate::OnQryMargin(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInstrumentMarginRateField))
    {
        spdlog::error("TradeEngine::OnQryMargin 消息长度不符 expected={} got={}", sizeof(CThostFtdcInstrumentMarginRateField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInstrumentMarginRateField*>(msg);

    spdlog::debug("OnQryMargin InstrumentID={} LongMargin={} ShortMargin={}",
        safe_str(ptr->InstrumentID),
        to_num_str(ptr->LongMarginRatioByVolume),
        to_num_str(ptr->ShortMarginRatioByVolume));
}

TradeEngine::TradeEngine()
    : d(new TradeEnginePrivate)
{

}

void TradeEngine::start()
{
    // 启动交易主流程
    d->m_MdApi->Init();
    d->m_TraderApi->Init();
}

void TradeEngine::setConfig(const shared_ptr<Config>& cfg)
{
    d->m_cfg = cfg;
    d->m_MdApi->SetConfig(cfg);
    d->m_TraderApi->SetConfig(cfg);
}

void TradeEngine::HandleMsg(const char* topic, size_t topicLen, const char* body, size_t bodyLen)
{
    // 预先定义 topic 到结构体大小映射
    static const unordered_map<string_view, MsgHandler> handlers = {
        {"text",            [this](auto... args) { d->OnText(args...); }},
        {"rsporder",        [this](auto... args) { d->OnRspOrderInsert(args...); }},
        {"rtnorder",        [this](auto... args) { d->OnRtnOrder(args...); }},
        {"rtntrade",        [this](auto... args) { d->OnRtnTrade(args...); }},
        {"qryorder",        [this](auto... args) { d->OnQryOrder(args...); }},
        {"qrytrade",        [this](auto... args) { d->OnQryTrade(args...); }},
        {"qrypos",          [this](auto... args) { d->OnQryPos(args...); }},
        {"qryaccount",      [this](auto... args) { d->OnQryAccount(args...); }},
        {"qryinstrument",   [this](auto... args) { d->OnQryInstrument(args...); }},
        {"qrycommission",   [this](auto... args) { d->OnQryCommission(args...); }},
        {"qrymargin",       [this](auto... args) { d->OnQryMargin(args...); }}
    };

    // 这里再按 topic 分发、强转结构体
    string_view name(topic, topicLen);
    if (auto it = handlers.find(name); it != handlers.end())
        it->second(body, bodyLen);          // 正确传参
    else
        spdlog::warn("unknown topic: {}", name);
}
