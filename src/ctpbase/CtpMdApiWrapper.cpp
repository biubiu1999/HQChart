#include "CtpMdApiWrapper.h"


CtpMdApiWrapper::CtpMdApiWrapper(const std::string& flowPath)
    : api_(CThostFtdcMdApi::CreateFtdcMdApi(flowPath.c_str()))
{
}

CtpMdApiWrapper::~CtpMdApiWrapper()
{
    if (api_) api_->Release();
}

void CtpMdApiWrapper::Init()
{
    api_->RegisterSpi(this);
    api_->Init();
}

void CtpMdApiWrapper::Login(const std::string& brokerId, const std::string& userId, const std::string& password, const std::string& frontAddr)
{
    api_->RegisterFront(const_cast<char*>(frontAddr.c_str()));
    CThostFtdcReqUserLoginField req = {};
    strcpy_s(req.BrokerID, sizeof(req.BrokerID), brokerId.c_str());
    strcpy_s(req.UserID, sizeof(req.UserID), userId.c_str());
    strcpy_s(req.Password, sizeof(req.Password), password.c_str());
    api_->ReqUserLogin(&req, 0);
}

void CtpMdApiWrapper::Subscribe(const std::vector<std::string>& instruments)
{
    std::vector<char*> insts;
    for (const auto& inst : instruments) insts.push_back(const_cast<char*>(inst.c_str()));
    api_->SubscribeMarketData(insts.data(), insts.size());
}

void CtpMdApiWrapper::SetOnTick(OnTickCallback cb)
{
    onTick_ = cb;
}

void CtpMdApiWrapper::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData)
{
    if (onTick_) onTick_(pDepthMarketData);
}
