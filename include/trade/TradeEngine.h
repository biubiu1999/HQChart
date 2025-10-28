#pragma once

#include "Config.h"

#include <memory>

class TradeEnginePrivate;
class TradeEngine
{
public:
    TradeEngine();
    ~TradeEngine();

    void setConfig(const std::shared_ptr<Config>& cfg);
    void Init();
    void start();
    void stop();
    void Join();

private:
    TradeEnginePrivate* d;
};
