#include "TradeEngine.h"

#include "CTPMdApi.h"
#include "CTPTraderApi.h"
#include "MarketData.h"
#include "OrderManager.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>
#include <string>

using namespace std;

class TradeEnginePrivate
{
public:
    TradeEnginePrivate();
    ~TradeEnginePrivate();

public:
    std::shared_ptr<CTPMdApi> m_MdApi;
    std::shared_ptr<CTPTraderApi> m_TraderApi;

    std::shared_ptr<Config> m_cfg; 
    std::shared_ptr<MarketData> m_marketData;
    std::shared_ptr<OrderManager> m_orderManager;
};

TradeEnginePrivate::TradeEnginePrivate()
    : m_MdApi(std::make_shared<CTPMdApi>("./flow/"))
    , m_TraderApi(std::make_shared<CTPTraderApi>("./flow/"))
    , m_cfg(nullptr)
    , m_marketData(nullptr)
    , m_orderManager(nullptr)
{
}

TradeEnginePrivate::~TradeEnginePrivate()
{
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

void TradeEngine::setConfig(const std::shared_ptr<Config>& cfg)
{
    d->m_cfg = cfg;
    d->m_MdApi->SetConfig(cfg);
    d->m_TraderApi->SetConfig(cfg);
}

void TradeEngine::HandleMsg(const string& msg)
{
    if (msg == "MdFrontConnected")
    {
        spdlog::info("TradeEngine::HandleMsg 收到行情前置连接成功消息，开始登录行情服务器");
        d->m_MdApi->Login();
    }
    else if (msg == "MdLoginSuccess")
    {
        spdlog::info("TradeEngine::HandleMsg 收到行情登录成功消息，开始订阅行情");
        vector<string> instruments = { "au2512", "i2601", "SA601", "IF2512","sc2512" };
        d->m_MdApi->Subscribe(instruments);
    }
    else if (msg == "TraderFrontConnected")
    {
        spdlog::info("TradeEngine::HandleMsg 收到交易前置连接成功消息，开始认证");
        vector<string> instruments = { "au2512", "i2601", "SA601", "IF2512","sc2512" };
        d->m_TraderApi->Authenticate();
    }
    else if (msg == "TraderAuthenticated")
    {
        spdlog::info("TradeEngine::HandleMsg 收到认证成功消息，开始登录");
        d->m_TraderApi->Login();
    }
    else if (msg == "TraderLoginSuccess")
    {
        spdlog::info("TradeEngine::HandleMsg 收到交易登录成功消息");
    }
    
}