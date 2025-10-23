#include "TradeEngine.h"

#include "CTPMdApi.h"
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
    std::shared_ptr<CTPMdApi> m_api;
    std::shared_ptr<Config> m_cfg; 
    std::shared_ptr<MarketData> m_marketData;
    std::shared_ptr<OrderManager> m_orderManager;
};

TradeEnginePrivate::TradeEnginePrivate()
    : m_api(std::make_shared<CTPMdApi>("./flow/"))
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
    d->m_api->Init();
}

void TradeEngine::setConfig(const std::shared_ptr<Config>& cfg)
{
    d->m_cfg = cfg;
    d->m_api->SetConfig(cfg);
}

void TradeEngine::HandleMsg(const string& msg)
{
    if (msg == "MdFrontConnected")
    {
        spdlog::info("TradeEngine::HandleMsg 收到行情前置连接成功消息，开始登录行情服务器");
        d->m_api->Login();
    }
    else if (msg == "MdLoginSuccess")
    {
        spdlog::info("TradeEngine::HandleMsg 收到行情登录成功消息，开始订阅行情");
        vector<string> instruments = { "au2512", "i2601", "SA601", "IF2512","sc2512" };
        d->m_api->Subscribe(instruments);
    }

}