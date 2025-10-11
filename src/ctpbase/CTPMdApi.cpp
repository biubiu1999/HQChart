#include "CTPMdApi.h"
#include <stdio.h>
#include <spdlog/spdlog.h>

CTPMdHandler::CTPMdHandler()
{

}

CTPMdHandler::~CTPMdHandler()
{

}

void CTPMdHandler::OnFrontConnected()
{
    spdlog::info("<OnFrontConnected>\n");

    spdlog::info("</OnFrontConnected>\n");
};

void CTPMdHandler::OnFrontDisconnected(int nReason)
{
    spdlog::info("<OnFrontDisconnected>\n");
    spdlog::info("\tnReason [%d]\n", nReason);
    spdlog::info("</OnFrontDisconnected>\n");
}

void CTPMdHandler::OnHeartBeatWarning(int nTimeLapse)
{
    spdlog::info("<OnHeartBeatWarning>\n");
    spdlog::info("\tnTimeLapse [%d]\n", nTimeLapse);
    spdlog::info("</OnHeartBeatWarning>\n");
}

void CTPMdHandler::OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUserLogin>\n");
    if (pRspUserLogin)
    {
        spdlog::info("\tTradingDay [%s]\n", pRspUserLogin->TradingDay);
        spdlog::info("\tLoginTime [%s]\n", pRspUserLogin->LoginTime);
        spdlog::info("\tBrokerID [%s]\n", pRspUserLogin->BrokerID);
        spdlog::info("\tUserID [%s]\n", pRspUserLogin->UserID);
        spdlog::info("\tSystemName [%s]\n", pRspUserLogin->SystemName);
        spdlog::info("\tMaxOrderRef [%s]\n", pRspUserLogin->MaxOrderRef);
        spdlog::info("\tSHFETime [%s]\n", pRspUserLogin->SHFETime);
        spdlog::info("\tDCETime [%s]\n", pRspUserLogin->DCETime);
        spdlog::info("\tCZCETime [%s]\n", pRspUserLogin->CZCETime);
        spdlog::info("\tFFEXTime [%s]\n", pRspUserLogin->FFEXTime);
        spdlog::info("\tINETime [%s]\n", pRspUserLogin->INETime);
        spdlog::info("\tSysVersion [%s]\n", pRspUserLogin->SysVersion);
        spdlog::info("\tGFEXTime [%s]\n", pRspUserLogin->GFEXTime);
        spdlog::info("\tFrontID [%d]\n", pRspUserLogin->FrontID);
        spdlog::info("\tSessionID [%d]\n", pRspUserLogin->SessionID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspUserLogin>\n");
};

void CTPMdHandler::OnRspUserLogout(CThostFtdcUserLogoutField* pUserLogout, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUserLogout>\n");
    if (pUserLogout)
    {
        spdlog::info("\tBrokerID [%s]\n", pUserLogout->BrokerID);
        spdlog::info("\tUserID [%s]\n", pUserLogout->UserID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspUserLogout>\n");
};

///请求查询组播合约响应
void CTPMdHandler::OnRspQryMulticastInstrument(CThostFtdcMulticastInstrumentField* pMulticastInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspQryMulticastInstrument>\n");
    if (pMulticastInstrument)
    {
        spdlog::info("\tTopicID [%d]\n", pMulticastInstrument->TopicID);
        spdlog::info("\tInstrumentNo [%d]\n", pMulticastInstrument->InstrumentNo);
        spdlog::info("\tCodePrice [%lf]\n", pMulticastInstrument->CodePrice);
        spdlog::info("\tVolumeMultiple [%d]\n", pMulticastInstrument->VolumeMultiple);
        spdlog::info("\tPriceTick [%lf]\n", pMulticastInstrument->PriceTick);
        spdlog::info("\tInstrumentID [%s]\n", pMulticastInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID); 
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);
        
    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspQryMulticastInstrument>\n");
}

void CTPMdHandler::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspError>\n");
    if (pRspInfo)
    {
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspError>\n");
};

///订阅行情应答
void CTPMdHandler::OnRspSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspSubMarketData>\n");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [%s]\n", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspSubMarketData>\n");
}

///取消订阅行情应答
void CTPMdHandler::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUnSubMarketData>\n");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [%s]\n", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspUnSubMarketData>\n");
}

///订阅询价应答
void CTPMdHandler::OnRspSubForQuoteRsp(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspSubForQuoteRsp>\n");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [%s]\n", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspSubForQuoteRsp>\n");
}

///取消订阅询价应答
void CTPMdHandler::OnRspUnSubForQuoteRsp(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUnSubForQuoteRsp>\n");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [%s]\n", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [%d]\n", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [%s]\n", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [%d]\n", nRequestID);
    spdlog::info("\tbIsLast [%d]\n", bIsLast);
    spdlog::info("</OnRspUnSubForQuoteRsp>\n");
}

///深度行情通知
void CTPMdHandler::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData)
{
    spdlog::info("<OnRtnDepthMarketData>\n");
    if (pDepthMarketData)
    {
        spdlog::info("\tTradingDay [%s]\n", pDepthMarketData->TradingDay);
        spdlog::info("\tExchangeID [%s]\n", pDepthMarketData->ExchangeID);
        spdlog::info("\tLastPrice [%lf]\n", pDepthMarketData->LastPrice);
        spdlog::info("\tPreSettlementPrice [%lf]\n", pDepthMarketData->PreSettlementPrice);
        spdlog::info("\tPreClosePrice [%lf]\n", pDepthMarketData->PreClosePrice);
        spdlog::info("\tPreOpenInterest [%lf]\n", pDepthMarketData->PreOpenInterest);
        spdlog::info("\tOpenPrice [%lf]\n", pDepthMarketData->OpenPrice);
        spdlog::info("\tHighestPrice [%lf]\n", pDepthMarketData->HighestPrice);
        spdlog::info("\tLowestPrice [%lf]\n", pDepthMarketData->LowestPrice);
        spdlog::info("\tVolume [%d]\n", pDepthMarketData->Volume);
        spdlog::info("\tTurnover [%lf]\n", pDepthMarketData->Turnover);
        spdlog::info("\tOpenInterest [%lf]\n", pDepthMarketData->OpenInterest);
        spdlog::info("\tClosePrice [%lf]\n", pDepthMarketData->ClosePrice);
        spdlog::info("\tSettlementPrice [%lf]\n", pDepthMarketData->SettlementPrice);
        spdlog::info("\tUpperLimitPrice [%lf]\n", pDepthMarketData->UpperLimitPrice);
        spdlog::info("\tLowerLimitPrice [%lf]\n", pDepthMarketData->LowerLimitPrice);
        spdlog::info("\tPreDelta [%lf]\n", pDepthMarketData->PreDelta);
        spdlog::info("\tCurrDelta [%lf]\n", pDepthMarketData->CurrDelta);
        spdlog::info("\tUpdateTime [%s]\n", pDepthMarketData->UpdateTime);
        spdlog::info("\tUpdateMillisec [%d]\n", pDepthMarketData->UpdateMillisec);
        spdlog::info("\tBidPrice1 [%lf]\n", pDepthMarketData->BidPrice1);
        spdlog::info("\tBidVolume1 [%d]\n", pDepthMarketData->BidVolume1);
        spdlog::info("\tAskPrice1 [%lf]\n", pDepthMarketData->AskPrice1);
        spdlog::info("\tAskVolume1 [%d]\n", pDepthMarketData->AskVolume1);
        spdlog::info("\tBidPrice2 [%lf]\n", pDepthMarketData->BidPrice2);
        spdlog::info("\tBidVolume2 [%d]\n", pDepthMarketData->BidVolume2);
        spdlog::info("\tAskPrice2 [%lf]\n", pDepthMarketData->AskPrice2);
        spdlog::info("\tAskVolume2 [%d]\n", pDepthMarketData->AskVolume2);
        spdlog::info("\tBidPrice3 [%lf]\n", pDepthMarketData->BidPrice3);
        spdlog::info("\tBidVolume3 [%d]\n", pDepthMarketData->BidVolume3);
        spdlog::info("\tAskPrice3 [%lf]\n", pDepthMarketData->AskPrice3);
        spdlog::info("\tAskVolume3 [%d]\n", pDepthMarketData->AskVolume3);
        spdlog::info("\tBidPrice4 [%lf]\n", pDepthMarketData->BidPrice4);
        spdlog::info("\tBidVolume4 [%d]\n", pDepthMarketData->BidVolume4);
        spdlog::info("\tAskPrice4 [%lf]\n", pDepthMarketData->AskPrice4);
        spdlog::info("\tAskVolume4 [%d]\n", pDepthMarketData->AskVolume4);
        spdlog::info("\tBidPrice5 [%lf]\n", pDepthMarketData->BidPrice5);
        spdlog::info("\tBidVolume5 [%d]\n", pDepthMarketData->BidVolume5);
        spdlog::info("\tAskPrice5 [%lf]\n", pDepthMarketData->AskPrice5);
        spdlog::info("\tAskVolume5 [%d]\n", pDepthMarketData->AskVolume5);
        spdlog::info("\tAveragePrice [%lf]\n", pDepthMarketData->AveragePrice);
        spdlog::info("\tActionDay [%s]\n", pDepthMarketData->ActionDay);
        spdlog::info("\tInstrumentID [%s]\n", pDepthMarketData->InstrumentID);
        spdlog::info("\tExchangeInstID [%s]\n", pDepthMarketData->ExchangeInstID);
        spdlog::info("\tBandingUpperPrice [%lf]\n", pDepthMarketData->BandingUpperPrice);
        spdlog::info("\tBandingLowerPrice [%lf]\n", pDepthMarketData->BandingLowerPrice);
    }
    spdlog::info("</OnRtnDepthMarketData>\n");
}

void CTPMdHandler::OnRtnForQuoteRsp(CThostFtdcForQuoteRspField* pForQuoteRsp)
{
    spdlog::info("<OnRtnForQuoteRsp>\n");
    if (pForQuoteRsp)
    {
        spdlog::info("\tTradingDay [%s]\n", pForQuoteRsp->TradingDay);
        spdlog::info("\treserve1 [%s]\n", pForQuoteRsp->reserve1);
        spdlog::info("\tForQuoteSysID [%s]\n", pForQuoteRsp->ForQuoteSysID);
        spdlog::info("\tForQuoteTime [%s]\n", pForQuoteRsp->ForQuoteTime);
        spdlog::info("\tActionDay [%s]\n", pForQuoteRsp->ActionDay);
        spdlog::info("\tExchangeID [%s]\n", pForQuoteRsp->ExchangeID);
        spdlog::info("\tInstrumentID [%s]\n", pForQuoteRsp->InstrumentID);
    }
    spdlog::info("</OnRtnForQuoteRsp>\n");
};


CTPMdApi::CTPMdApi(const std::string& flowPath)
{
    m_pApi = CThostFtdcMdApi::CreateFtdcMdApi(flowPath.c_str());
    spdlog::info("CTPMdApi::CTPMdApi CreateFtdcMdApi flowPath=[%s]\n", flowPath.c_str());
}

CTPMdApi::~CTPMdApi()
{
    if (m_pApi)
    {
        m_pApi->Release();
        m_pApi = nullptr;
    }
}

void CTPMdApi::Init()
{
    // 创建并注册行情回调处理器
    static CTPMdHandler spi; // 保证生命周期
    if (m_pApi)
    {
        m_pApi->RegisterSpi(&spi);
        m_pApi->Init();
        spdlog::info("CTPMdApi::Init 完成注册SPI并初始化API");
    }
    else
    {
        spdlog::error("CTPMdApi::Init m_pApi为空，无法初始化");
    }
}

void CTPMdApi::Login(const std::string& brokerId, const std::string& userId, const std::string& ps, const std::string& addr)
{
    if (!m_pApi)
    {
        spdlog::error("CTPMdApi::Login m_pApi为空，无法登录");
        return;
    }

    // 注册前置地址
    m_pApi->RegisterFront(const_cast<char*>(addr.c_str()));

    // 构造登录请求
    CThostFtdcReqUserLoginField reqLogin = {};
    strncpy(reqLogin.BrokerID, brokerId.c_str(), sizeof(reqLogin.BrokerID) - 1);
    strncpy(reqLogin.UserID, userId.c_str(), sizeof(reqLogin.UserID) - 1);
    strncpy(reqLogin.Password, ps.c_str(), sizeof(reqLogin.Password) - 1);

    int reqId = 1; // 可自定义递增
    int ret = m_pApi->ReqUserLogin(&reqLogin, reqId);
    spdlog::info("CTPMdApi::Login 发起登录请求，BrokerID={}, UserID={}, Addr={}, 返回值={}", brokerId, userId, addr, ret);
}

void CTPMdApi::Subscribe(const std::vector<std::string>& vecInstrId)
{
    if (!m_pApi)
    {
        spdlog::error("CTPMdApi::Subscribe m_pApi为空，无法订阅行情");
        return;
    }
    if (vecInstrId.empty())
    {
        spdlog::warn("CTPMdApi::Subscribe 合约ID列表为空");
        return;
    }

    // 构造合约ID数组
    std::vector<char*> instrIds;
    for (const auto& id : vecInstrId)
    {
        instrIds.push_back(const_cast<char*>(id.c_str()));
    }

    int ret = m_pApi->SubscribeMarketData(instrIds.data(), static_cast<int>(instrIds.size()));
    spdlog::info("CTPMdApi::Subscribe 订阅行情，合约数量={}, 返回值={}", instrIds.size(), ret);
}