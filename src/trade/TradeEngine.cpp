#include "TradeEngine.h"

#include "CTPMdApi.h"
#include "CTPTraderApi.h"
#include "MarketData.h"
#include "OrderManager.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>

#include <string>

using namespace std;

namespace
{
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

    void HandleMsg(const char* topic, size_t topicLen, const char* body, size_t bodyLen);
    void WorkThread();
    void stop();

public:
    shared_ptr<CTPMdApi> m_MdApi;
    shared_ptr<CTPTraderApi> m_TraderApi;

    shared_ptr<Config> m_cfg; 
    shared_ptr<MarketData> m_marketData;
    shared_ptr<OrderManager> m_orderManager;

    zmq::context_t m_ctx;
    zmq::socket_t m_sock;
    ZmqPush m_pusher;

    // 消息循环，接收行情和交易消息
    zmq::context_t m_ctx_pull;

    zmq::socket_t m_sock_md;
    zmq::socket_t m_sock_td;

    std::thread m_thread;
    std::atomic<bool> m_running;
};

TradeEnginePrivate::TradeEnginePrivate()
    : m_MdApi(make_shared<CTPMdApi>("./flow/"))
    , m_TraderApi(make_shared<CTPTraderApi>("./flow/"))
    , m_cfg(nullptr)
    , m_marketData(nullptr)
    , m_orderManager(nullptr)
    , m_ctx(1)
    , m_sock(m_ctx, zmq::socket_type::push)
    , m_pusher(m_sock)
    , m_ctx_pull(1)
    , m_sock_md(m_ctx_pull, zmq::socket_type::pull)
    , m_sock_td(m_ctx_pull, zmq::socket_type::pull)
    , m_running(false)
{
    m_sock.connect("tcp://127.0.0.1:5561");

    m_sock_md.bind("tcp://127.0.0.1:5555");
    m_sock_td.bind("tcp://127.0.0.1:5556");

    // 匿名 lambda 捕获 this 并调用成员函数
    m_thread = std::thread([this] { WorkThread(); });
}

TradeEnginePrivate::~TradeEnginePrivate()
{
    if (m_sock) zmq_close(m_sock);
    if (m_ctx) m_ctx.close();

    stop();
}

void TradeEnginePrivate::OnText(const char* msg, const std::size_t msgLen)
{
    std::string_view v(msg, msgLen);

    if (v == "MdFrontConnected")
    {
        if (msgLen != sizeof("MdFrontConnected") - 1) SPDLOG_WARN("收到行情前置连接成功消息，但消息长度不符");

        SPDLOG_INFO("TradeEngine::OnText 收到行情前置连接成功消息，开始登录行情服务器");
        m_MdApi->Login();
    }
    else if (v == "MdLoginSuccess")
    {
        if (msgLen != sizeof("MdLoginSuccess") - 1) SPDLOG_WARN("收到行情登录成功消息，但消息长度不符");

        SPDLOG_INFO("TradeEngine::OnText 收到行情登录成功消息，开始订阅行情");
        vector<string> instruments = { "au2512", "i2601", "SA601", "IF2512","sc2512", "au2512C1000", "au2512P856", "sc2512C480", "sc2512P450", "i2601C850", "i2601P750", "SA601C1860", "SA601P1100","IO2512-P-4700","IO2512-C-5000" };
        m_MdApi->Subscribe(instruments);
        m_MdApi->QryInstrument("");
    }
    else if (v == "TraderConnected")
    {
        if (msgLen != sizeof("TraderConnected") - 1) SPDLOG_WARN("收到交易前置连接成功消息，但消息长度不符");

        SPDLOG_INFO("TradeEngine::OnText 收到交易前置连接成功消息，开始认证");
        m_TraderApi->Authenticate();
    }
    else if (v == "TraderAuthenticated")
    {
        if (msgLen != sizeof("TraderAuthenticated") - 1) SPDLOG_WARN("收到认证成功消息，但消息长度不符");

        SPDLOG_INFO("TradeEngine::OnText 收到认证成功消息，开始登录");
        m_TraderApi->Login();
    }
    else if (v == "TraderLogin")
    {
        if (msgLen != sizeof("TraderLogin") - 1) SPDLOG_WARN("收到交易登录成功消息，但消息长度不符");

        SPDLOG_INFO("TradeEngine::OnText 收到交易登录成功消息");
        m_TraderApi->QryInstrument();
        m_TraderApi->QryAccount();
        m_TraderApi->QryOrder();
        m_TraderApi->QryTrade();
        m_TraderApi->QryCommissionRate("au2512");
        m_TraderApi->QryMarginRate("au2512");
        m_TraderApi->QryPosition();
    }
    else
    {
        SPDLOG_WARN("TradeEngine::OnText 未识别文本消息: {}", std::string_view(msg, msgLen));
    }
}

void TradeEnginePrivate::OnRspOrderInsert(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInputOrderField))
    {
        SPDLOG_ERROR("TradeEngine::OnRspOrderInsert 消息长度不符 expected={} got={}", sizeof(CThostFtdcInputOrderField), msgLen);
        return;
    }

    auto* ptr = reinterpret_cast<const CThostFtdcInputOrderField*>(msg);

    std::string orderRef = safe_str(ptr->OrderRef);
    std::string instr = safe_str(ptr->InstrumentID);
    std::string acct = safe_str(ptr->AccountID);
    std::string priceType = safe_str(&ptr->OrderPriceType);

    SPDLOG_INFO("OnRspOrderInsert OrderRef={} Instrument={} Account={} PriceType={}",
        orderRef, instr, acct, priceType);

    // 将回执转发给 OrderManager（约定 OrderRef 为前端 orderId 字符串）
    try {
        std::string report = "REPORT|" + orderRef + "|INSERTED";
        m_pusher.send(report);
        SPDLOG_DEBUG("Sent report -> {}", report);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("OnRspOrderInsert send report failed: {}", e.what());
    }
}

void TradeEnginePrivate::OnRtnOrder(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcOrderField))
    {
        SPDLOG_ERROR("TradeEngine::OnRtnOrder 消息长度不符 expected={} got={}", sizeof(CThostFtdcOrderField), msgLen);
        return;
    }

    auto* ptr = reinterpret_cast<const CThostFtdcOrderField*>(msg);

    std::string orderRef = safe_str(ptr->OrderRef);
    std::string instr = safe_str(ptr->InstrumentID);
    std::string account = safe_str(ptr->AccountID);
    std::string status = to_num_str(ptr->OrderStatus); // 使用数字表示状态，日志可读

    SPDLOG_INFO("OnRtnOrder OrderRef={} Instrument={} Account={} Status={} Type={}",
        orderRef, instr, account, status, to_num_str(ptr->OrderType));

    // 转发 Order 状态给 OrderManager（OrderRef 需与前端 orderId 对应）
    try {
        std::string report = "REPORT|" + orderRef + "|ORDER_STATUS:" + status;
        m_pusher.send(report);
        SPDLOG_DEBUG("Sent report -> {}", report);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("OnRtnOrder send report failed: {}", e.what());
    }
}

void TradeEnginePrivate::OnRtnTrade(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcTradeField))
    {
        SPDLOG_ERROR("TradeEngine::OnRtnTrade 消息长度不符 expected={} got={}", sizeof(CThostFtdcTradeField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcTradeField*>(msg);

    std::string orderRef = safe_str(ptr->OrderRef);
    std::string instr = safe_str(ptr->InstrumentID);
    std::string tradeId = safe_str(ptr->TradeID);
    std::string tradeDate = safe_str(ptr->TradeDate);
    std::string tradeTime = safe_str(ptr->TradeTime);

    SPDLOG_INFO("OnRtnTrade OrderRef={} TradeID={} Instrument={} Date={} Time={}",
        orderRef, tradeId, instr, tradeDate, tradeTime);

    // 成交回报 -> 通知 OrderManager/策略链路
    try {
        std::string report = "REPORT|" + orderRef + "|FILLED";
        m_pusher.send(report);
        SPDLOG_DEBUG("Sent report -> {}", report);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("OnRtnTrade send report failed: {}", e.what());
    }
}

void TradeEnginePrivate::OnQryOrder(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcOrderField))
    {
        SPDLOG_ERROR("TradeEngine::OnQryOrder 消息长度不符 expected={} got={}", sizeof(CThostFtdcOrderField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcOrderField*>(msg);

    SPDLOG_DEBUG("OnQryOrder OrderRef={} Instrument={} InsertDate={} InsertTime={} Status={}",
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
        SPDLOG_ERROR("TradeEngine::OnQryTrade 消息长度不符 expected={} got={}", sizeof(CThostFtdcTradeField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcTradeField*>(msg);

    SPDLOG_DEBUG("OnQryTrade TradeID={} OrderRef={} Instrument={} Date={} Time={}",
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
        SPDLOG_ERROR("TradeEngine::OnQryPos 消息长度不符 expected={} got={}", sizeof(CThostFtdcInvestorPositionField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInvestorPositionField*>(msg);

    SPDLOG_DEBUG("OnQryPos Instrument={} Commission={} ",
        safe_str(ptr->InstrumentID),
        to_num_str(ptr->Commission));
}

void TradeEnginePrivate::OnQryAccount(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcTradingAccountField))
    {
        SPDLOG_ERROR("TradeEngine::OnQryAccount 消息长度不符 expected={} got={}", sizeof(CThostFtdcTradingAccountField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcTradingAccountField*>(msg);

    SPDLOG_DEBUG("OnQryAccount AccountID={} CurrMargin={} Commission={} ExchangeMargin={}",
        safe_str(ptr->AccountID),
        to_num_str(ptr->CurrMargin),
        to_num_str(ptr->Commission),
        to_num_str(ptr->ExchangeMargin));
}

void TradeEnginePrivate::OnQryInstrument(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInstrumentField))
    {
        SPDLOG_ERROR("TradeEngine::OnQryInstrument 消息长度不符 expected={} got={}", sizeof(CThostFtdcInstrumentField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInstrumentField*>(msg);

    if (!m_marketData) {
        SPDLOG_ERROR("m_marketData is null when handling qryinstrument");
        return;
    }

    m_marketData->OnQryInstrument(*ptr);
}

void TradeEnginePrivate::OnQryCommission(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInstrumentCommissionRateField))
    {
        SPDLOG_ERROR("TradeEngine::OnQryCommission 消息长度不符 expected={} got={}", sizeof(CThostFtdcInstrumentCommissionRateField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInstrumentCommissionRateField*>(msg);

    SPDLOG_DEBUG("OnQryCommission InstrumentID={}", safe_str(ptr->InstrumentID));
}

void TradeEnginePrivate::OnQryMargin(const char* msg, const std::size_t msgLen)
{
    if (msgLen != sizeof(CThostFtdcInstrumentMarginRateField))
    {
        SPDLOG_ERROR("TradeEngine::OnQryMargin 消息长度不符 expected={} got={}", sizeof(CThostFtdcInstrumentMarginRateField), msgLen);
        return;
    }
    auto* ptr = reinterpret_cast<const CThostFtdcInstrumentMarginRateField*>(msg);

    SPDLOG_DEBUG("OnQryMargin InstrumentID={} LongMargin={} ShortMargin={}",
        safe_str(ptr->InstrumentID),
        to_num_str(ptr->LongMarginRatioByVolume),
        to_num_str(ptr->ShortMarginRatioByVolume));
}

// 消息处理函数
void TradeEnginePrivate::HandleMsg(const char* topic, size_t topicLen, const char* body, size_t bodyLen)
{
    // 预先定义 topic 到结构体大小映射
    static const unordered_map<string_view, MsgHandler> handlers = {
        {"text",            [this](auto... args) { OnText(args...); }},
        {"rsporder",        [this](auto... args) { OnRspOrderInsert(args...); }},
        {"rtnorder",        [this](auto... args) { OnRtnOrder(args...); }},
        {"rtntrade",        [this](auto... args) { OnRtnTrade(args...); }},
        {"qryorder",        [this](auto... args) { OnQryOrder(args...); }},
        {"qrytrade",        [this](auto... args) { OnQryTrade(args...); }},
        {"qrypos",          [this](auto... args) { OnQryPos(args...); }},
        {"qryaccount",      [this](auto... args) { OnQryAccount(args...); }},
        {"qryinstrument",   [this](auto... args) { OnQryInstrument(args...); }},
        {"qrycommission",   [this](auto... args) { OnQryCommission(args...); }},
        {"qrymargin",       [this](auto... args) { OnQryMargin(args...); }}
    };

    // 这里再按 topic 分发、强转结构体
    string_view name(topic, topicLen);
    if (auto it = handlers.find(name); it != handlers.end())
        it->second(body, bodyLen);          // 正确传参
    else
        SPDLOG_WARN("unknown topic: {}", name);
}

// 工作循环
void TradeEnginePrivate::WorkThread()
{
    std::vector<zmq::pollitem_t> items = {
        { m_sock_md, 0, ZMQ_POLLIN, 0 },
        { m_sock_td, 0, ZMQ_POLLIN, 0 } };

    while (true)
    {
        if (!m_running)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }

        zmq::poll(items, std::chrono::milliseconds(100));

        for (std::size_t i = 0; i < items.size(); ++i) {
            if (!(items[i].revents & ZMQ_POLLIN)) continue;

            zmq::socket_t& sub = (i == 0 ? m_sock_md : m_sock_td);
            zmq::message_t topicMsg, bodyMsg;
            zmq::recv_result_t r = sub.recv(topicMsg, zmq::recv_flags::none);
            if (r <= 0) SPDLOG_WARN("收到不完整消息，缺少 topic 部分");
            r = sub.recv(bodyMsg, zmq::recv_flags::none);
            if (r <= 0) SPDLOG_WARN("收到不完整消息，缺少 body 部分");

            // 整包交给引擎（topic + body）
            HandleMsg(static_cast<char*>(topicMsg.data()), topicMsg.size(), static_cast<char*>(bodyMsg.data()), bodyMsg.size());
        }
    }
}

void TradeEnginePrivate::stop()
{
    m_running = false;
    if (m_thread.joinable()) m_thread.join();
}


TradeEngine::TradeEngine()
    : d(new TradeEnginePrivate)
{

}

TradeEngine:: ~TradeEngine()
{
    if (d->m_thread.joinable()) d->m_thread.join();
    delete d;
}


void TradeEngine::SetConfig(const shared_ptr<Config>& cfg)
{
    d->m_cfg = cfg;
    d->m_MdApi->SetConfig(cfg);
    d->m_TraderApi->SetConfig(cfg);
}

void TradeEngine::SetMarketData(const std::shared_ptr<MarketData>& md)
{
    d->m_marketData = md;
}

void TradeEngine::Init()
{
    d->m_MdApi->Init();
    d->m_TraderApi->Init();
}

// 启动主循环
void TradeEngine::start()
{
    d->m_running = true;
}

void TradeEngine::stop()
{
    d->stop();
}

void TradeEngine::Join()
{
    if (d->m_thread.joinable()) d->m_thread.join();
}
