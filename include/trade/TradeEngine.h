#pragma once

#include "Config.h"

#include <memory>

class MarketData;
class TradeEnginePrivate;
class TradeEngine
{
public:
    TradeEngine();
    ~TradeEngine();

    void SetConfig(const std::shared_ptr<Config>& cfg);
    void SetMarketData(const std::shared_ptr<MarketData>& md);

    void Init();
    void start();
    void stop();
    void Join();

private:
    TradeEnginePrivate* d;
};
