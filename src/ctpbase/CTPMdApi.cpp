#include "CTPMdApi.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>

#include <stdio.h>

// ZeroMQ PUB
static zmq::context_t context(1);
static zmq::socket_t publisher(context, zmq::socket_type::pub);
static bool inited = false;

CTPMdHandler::CTPMdHandler()
{
    if (!inited)
    {
        publisher.bind("tcp://127.0.0.1:5555");
        inited = true;
    }
}

CTPMdHandler::~CTPMdHandler()
{

}

void CTPMdHandler::OnFrontConnected()
{
    spdlog::info("<OnFrontConnected>");

    if (inited)
    {
        zmq::message_t msg("MdFrontConnected", strlen("MdFrontConnected"));
        publisher.send(msg, zmq::send_flags::none);
    }

    spdlog::info("</OnFrontConnected>");
};

void CTPMdHandler::OnFrontDisconnected(int nReason)
{
    spdlog::info("<OnFrontDisconnected>");
    spdlog::info("\tnReason [{}]", nReason);
    spdlog::info("</OnFrontDisconnected>");
}

void CTPMdHandler::OnHeartBeatWarning(int nTimeLapse)
{
    spdlog::info("<OnHeartBeatWarning>");
    spdlog::info("\tnTimeLapse [{}]", nTimeLapse);
    spdlog::info("</OnHeartBeatWarning>");
}

void CTPMdHandler::OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUserLogin>");
    if (pRspUserLogin)
    {
        spdlog::info("\tTradingDay [{}]", pRspUserLogin->TradingDay);
        spdlog::info("\tLoginTime [{}]", pRspUserLogin->LoginTime);
        spdlog::info("\tBrokerID [{}]", pRspUserLogin->BrokerID);
        spdlog::info("\tUserID [{}]", pRspUserLogin->UserID);
        spdlog::info("\tSystemName [{}]", pRspUserLogin->SystemName);
        spdlog::info("\tMaxOrderRef [{}]", pRspUserLogin->MaxOrderRef);
        spdlog::info("\tSHFETime [{}]", pRspUserLogin->SHFETime);
        spdlog::info("\tDCETime [{}]", pRspUserLogin->DCETime);
        spdlog::info("\tCZCETime [{}]", pRspUserLogin->CZCETime);
        spdlog::info("\tFFEXTime [{}]", pRspUserLogin->FFEXTime);
        spdlog::info("\tINETime [{}]", pRspUserLogin->INETime);
        spdlog::info("\tSysVersion [{}]", pRspUserLogin->SysVersion);
        spdlog::info("\tGFEXTime [{}]", pRspUserLogin->GFEXTime);
        spdlog::info("\tFrontID [{}]", pRspUserLogin->FrontID);
        spdlog::info("\tSessionID [{}]", pRspUserLogin->SessionID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);

        if (inited)
        {
            zmq::message_t msg("MdLoginSuccess", strlen("MdLoginSuccess"));
            publisher.send(msg, zmq::send_flags::none);
        }
    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspUserLogin>");
};

void CTPMdHandler::OnRspUserLogout(CThostFtdcUserLogoutField* pUserLogout, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUserLogout>");
    if (pUserLogout)
    {
        spdlog::info("\tBrokerID [{}]", pUserLogout->BrokerID);
        spdlog::info("\tUserID [{}]", pUserLogout->UserID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);
    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspUserLogout>");
};

///请求查询组播合约响应
void CTPMdHandler::OnRspQryMulticastInstrument(CThostFtdcMulticastInstrumentField* pMulticastInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspQryMulticastInstrument>");
    if (pMulticastInstrument)
    {
        spdlog::info("\tTopicID [{}]", pMulticastInstrument->TopicID);
        spdlog::info("\tInstrumentNo [{}]", pMulticastInstrument->InstrumentNo);
        spdlog::info("\tCodePrice [{}]", pMulticastInstrument->CodePrice);
        spdlog::info("\tVolumeMultiple [{}]", pMulticastInstrument->VolumeMultiple);
        spdlog::info("\tPriceTick [{}]", pMulticastInstrument->PriceTick);
        spdlog::info("\tInstrumentID [{}]", pMulticastInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID); 
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        
    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspQryMulticastInstrument>");
}

void CTPMdHandler::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspError>");
    if (pRspInfo)
    {
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);
    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspError>");
};

///订阅行情应答
void CTPMdHandler::OnRspSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspSubMarketData>");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspSubMarketData>");
}

///取消订阅行情应答
void CTPMdHandler::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUnSubMarketData>");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspUnSubMarketData>");
}

///订阅询价应答
void CTPMdHandler::OnRspSubForQuoteRsp(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspSubForQuoteRsp>");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspSubForQuoteRsp>");
}

///取消订阅询价应答
void CTPMdHandler::OnRspUnSubForQuoteRsp(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    spdlog::info("<OnRspUnSubForQuoteRsp>");
    if (pSpecificInstrument)
    {
        spdlog::info("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        spdlog::info("\tErrorID [{}]", pRspInfo->ErrorID);
        spdlog::info("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    spdlog::info("\tnRequestID [{}]", nRequestID);
    spdlog::info("\tbIsLast [{}]", bIsLast);
    spdlog::info("</OnRspUnSubForQuoteRsp>");
}

///深度行情通知
void CTPMdHandler::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData)
{
    spdlog::info("<OnRtnDepthMarketData>");
    if (pDepthMarketData)
    {
        spdlog::info("\tTradingDay [{}]", pDepthMarketData->TradingDay);
        spdlog::info("\tExchangeID [{}]", pDepthMarketData->ExchangeID);
        spdlog::info("\tLastPrice [{}]", pDepthMarketData->LastPrice);
        spdlog::info("\tPreSettlementPrice [{}]", pDepthMarketData->PreSettlementPrice);
        spdlog::info("\tPreClosePrice [{}]", pDepthMarketData->PreClosePrice);
        spdlog::info("\tPreOpenInterest [{}]", pDepthMarketData->PreOpenInterest);
        spdlog::info("\tOpenPrice [{}]", pDepthMarketData->OpenPrice);
        spdlog::info("\tHighestPrice [{}]", pDepthMarketData->HighestPrice);
        spdlog::info("\tLowestPrice [{}]", pDepthMarketData->LowestPrice);
        spdlog::info("\tVolume [{}]", pDepthMarketData->Volume);
        spdlog::info("\tTurnover [{}]", pDepthMarketData->Turnover);
        spdlog::info("\tOpenInterest [{}]", pDepthMarketData->OpenInterest);
        spdlog::info("\tClosePrice [{}]", pDepthMarketData->ClosePrice);
        spdlog::info("\tSettlementPrice [{}]", pDepthMarketData->SettlementPrice);
        spdlog::info("\tUpperLimitPrice [{}]", pDepthMarketData->UpperLimitPrice);
        spdlog::info("\tLowerLimitPrice [{}]", pDepthMarketData->LowerLimitPrice);
        spdlog::info("\tPreDelta [{}]", pDepthMarketData->PreDelta);
        spdlog::info("\tCurrDelta [{}]", pDepthMarketData->CurrDelta);
        spdlog::info("\tUpdateTime [{}]", pDepthMarketData->UpdateTime);
        spdlog::info("\tUpdateMillisec [{}]", pDepthMarketData->UpdateMillisec);
        spdlog::info("\tBidPrice1 [{}]", pDepthMarketData->BidPrice1);
        spdlog::info("\tBidVolume1 [{}]", pDepthMarketData->BidVolume1);
        spdlog::info("\tAskPrice1 [{}]", pDepthMarketData->AskPrice1);
        spdlog::info("\tAskVolume1 [{}]", pDepthMarketData->AskVolume1);
        spdlog::info("\tBidPrice2 [{}]", pDepthMarketData->BidPrice2);
        spdlog::info("\tBidVolume2 [{}]", pDepthMarketData->BidVolume2);
        spdlog::info("\tAskPrice2 [{}]", pDepthMarketData->AskPrice2);
        spdlog::info("\tAskVolume2 [{}]", pDepthMarketData->AskVolume2);
        spdlog::info("\tBidPrice3 [{}]", pDepthMarketData->BidPrice3);
        spdlog::info("\tBidVolume3 [{}]", pDepthMarketData->BidVolume3);
        spdlog::info("\tAskPrice3 [{}]", pDepthMarketData->AskPrice3);
        spdlog::info("\tAskVolume3 [{}]", pDepthMarketData->AskVolume3);
        spdlog::info("\tBidPrice4 [{}]", pDepthMarketData->BidPrice4);
        spdlog::info("\tBidVolume4 [{}]", pDepthMarketData->BidVolume4);
        spdlog::info("\tAskPrice4 [{}]", pDepthMarketData->AskPrice4);
        spdlog::info("\tAskVolume4 [{}]", pDepthMarketData->AskVolume4);
        spdlog::info("\tBidPrice5 [{}]", pDepthMarketData->BidPrice5);
        spdlog::info("\tBidVolume5 [{}]", pDepthMarketData->BidVolume5);
        spdlog::info("\tAskPrice5 [{}]", pDepthMarketData->AskPrice5);
        spdlog::info("\tAskVolume5 [{}]", pDepthMarketData->AskVolume5);
        spdlog::info("\tAveragePrice [{}]", pDepthMarketData->AveragePrice);
        spdlog::info("\tActionDay [{}]", pDepthMarketData->ActionDay);
        spdlog::info("\tInstrumentID [{}]", pDepthMarketData->InstrumentID);
        spdlog::info("\tExchangeInstID [{}]", pDepthMarketData->ExchangeInstID);
        spdlog::info("\tBandingUpperPrice [{}]", pDepthMarketData->BandingUpperPrice);
        spdlog::info("\tBandingLowerPrice [{}]", pDepthMarketData->BandingLowerPrice);
    }
    spdlog::info("</OnRtnDepthMarketData>");
}

void CTPMdHandler::OnRtnForQuoteRsp(CThostFtdcForQuoteRspField* pForQuoteRsp)
{
    spdlog::info("<OnRtnForQuoteRsp>");
    if (pForQuoteRsp)
    {
        spdlog::info("\tTradingDay [{}]", pForQuoteRsp->TradingDay);
        spdlog::info("\treserve1 [{}]", pForQuoteRsp->reserve1);
        spdlog::info("\tForQuoteSysID [{}]", pForQuoteRsp->ForQuoteSysID);
        spdlog::info("\tForQuoteTime [{}]", pForQuoteRsp->ForQuoteTime);
        spdlog::info("\tActionDay [{}]", pForQuoteRsp->ActionDay);
        spdlog::info("\tExchangeID [{}]", pForQuoteRsp->ExchangeID);
        spdlog::info("\tInstrumentID [{}]", pForQuoteRsp->InstrumentID);
    }
    spdlog::info("</OnRtnForQuoteRsp>");
};


CTPMdApi::CTPMdApi(const std::string& flowPath)
    : m_pCfg(nullptr)
{
    m_pApi = CThostFtdcMdApi::CreateFtdcMdApi(flowPath.c_str());
    spdlog::info("CreateFtdcMdApi flowPath={} version={}", flowPath.c_str(), m_pApi->GetApiVersion());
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
        const auto& port = m_pCfg->GetTrickPort();
        for (auto ip : m_pCfg->GetIPList())
        {
            string addr = "tcp://" + ip + ":" + port;
            m_pApi->RegisterFront(const_cast<char*>(addr.c_str()));
        }
        
        m_pApi->Init();
        spdlog::info("CTPMdApi::Init 完成注册SPI并初始化API");
    }
    else
    {
        spdlog::error("CTPMdApi::Init m_pApi为空，无法初始化");
    }
}

void CTPMdApi::SetConfig(const std::shared_ptr<Config>& cfg)
{
    m_pCfg = cfg;
}

void CTPMdApi::Login()
{
    if (!m_pApi)
    {
        spdlog::error("CTPMdApi::Login m_pApi为空，无法登录");
        return;
    }

    // 构造登录请求
    CThostFtdcReqUserLoginField reqLogin = {};
    strncpy(reqLogin.BrokerID, m_pCfg->GetBrokerID().c_str(), sizeof(reqLogin.BrokerID) - 1);
    strncpy(reqLogin.UserID, m_pCfg->GetUserID().c_str(), sizeof(reqLogin.UserID) - 1);
    strncpy(reqLogin.Password, m_pCfg->GetPassword().c_str(), sizeof(reqLogin.Password) - 1);

    int reqId = 1; // 可自定义递增
    int ret = m_pApi->ReqUserLogin(&reqLogin, reqId);
    spdlog::info("CTPMdApi::Login 发起登录请求，BrokerID={}, UserID={}, 返回值={}", reqLogin.BrokerID, reqLogin.UserID, ret);
}

void CTPMdApi::Subscribe(const std::vector<std::string>& vecInstrId)
{
    //spdlog::info("trading date:{}", m_pApi->GetTradingDay());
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

    ret = m_pApi->SubscribeForQuoteRsp(instrIds.data(), static_cast<int>(instrIds.size()));
    spdlog::info("CTPMdApi::Subscribe 订阅询价，合约数量={}, 返回值={}", instrIds.size(), ret);


}