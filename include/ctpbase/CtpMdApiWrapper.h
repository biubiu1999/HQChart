#pragma once
#include "ThostFtdcMdApi.h"

#include <string>
#include <functional>
#include <vector>

class CtpMdApiWrapper : public CThostFtdcMdSpi
{
public:
    using OnTickCallback = std::function<void(const CThostFtdcDepthMarketDataField*)>;

    CtpMdApiWrapper(const std::string& flowPath);
    ~CtpMdApiWrapper();

    void Init();
    void Login(const std::string& brokerId, const std::string& userId, const std::string& password, const std::string& frontAddr);
    void Subscribe(const std::vector<std::string>& instruments);
    void SetOnTick(OnTickCallback cb);

    // SPI»Øµ÷
    void OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData) override;

private:
    CThostFtdcMdApi* api_;
    OnTickCallback onTick_;
};