#pragma once

#include "Config.h"

#include <memory>

class TradeEnginePrivate;
class TradeEngine
{
public:
    TradeEngine();
    void start();
    void setConfig(const std::shared_ptr<Config>& cfg);
    void HandleMsg(const string& msg);

private:
    TradeEnginePrivate* d;
};