#include "TradeEngine.h"

#include "CTPMdApi.h"
#include "MarketData.h"
#include "OrderManager.h"

#include <spdlog/spdlog.h>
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
    : m_api(std::make_shared<CTPMdApi>("./mdflow"))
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
    string addr = "tcp://" + d->m_cfg->GetActivaIP() + ":" + d->m_cfg->GetTrickPort();
    d->m_api->Login(d->m_cfg->GetBrokerID(), d->m_cfg->GetUserID(), d->m_cfg->GetPassword(), addr);
    d->m_api->Subscribe({ "AU2512", "SC2511" });
}

void TradeEngine::setConfig(const std::shared_ptr<Config>& cfg)
{

}