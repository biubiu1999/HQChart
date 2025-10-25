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
    void HandleMsg(const char* topic, std::size_t topicLen, const char* body, std::size_t bodyLen);

private:
    TradeEnginePrivate* d;
};