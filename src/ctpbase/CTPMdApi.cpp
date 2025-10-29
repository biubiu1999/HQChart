#include "CTPMdApi.h"

#include "MarketDataMessage.h"
#include "SpscQueue.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>

#include <stdio.h>
#include <filesystem>

namespace fs = std::filesystem;

extern SpscQueue<MdPacket> g_mdQueue; // 定义在 MarketData.cpp

class CTPMdHandlerPrivate
{
public:
    CTPMdHandlerPrivate();
    ~CTPMdHandlerPrivate();

public:
    // zmq define
    zmq::context_t m_ctx;
    zmq::socket_t m_sock;
    ZmqPush m_pusher;
};

CTPMdHandlerPrivate::CTPMdHandlerPrivate()
    : m_ctx(1)
    , m_sock(m_ctx, zmq::socket_type::push)
    , m_pusher(m_sock)
{
    zmq_connect(m_sock, "tcp://127.0.0.1:5555");
    SPDLOG_INFO("CTPMdHandler connect 5555 port.");
}

CTPMdHandlerPrivate::~CTPMdHandlerPrivate()
{
    if (m_sock) zmq_close(m_sock);
    if (m_ctx) m_ctx.close();
}

CTPMdHandler::CTPMdHandler()
    : d(new CTPMdHandlerPrivate())
{

}

CTPMdHandler::~CTPMdHandler()
{

}

void CTPMdHandler::OnFrontConnected()
{
    SPDLOG_DEBUG("<OnFrontConnected>");
    d->m_pusher.send("MdFrontConnected");
    SPDLOG_DEBUG("</OnFrontConnected>");
};

void CTPMdHandler::OnFrontDisconnected(int nReason)
{
    SPDLOG_DEBUG("<OnFrontDisconnected>");
    SPDLOG_DEBUG("\tnReason [{}]", nReason);
    SPDLOG_DEBUG("</OnFrontDisconnected>");
}

void CTPMdHandler::OnHeartBeatWarning(int nTimeLapse)
{
    SPDLOG_DEBUG("<OnHeartBeatWarning>");
    SPDLOG_DEBUG("\tnTimeLapse [{}]", nTimeLapse);
    SPDLOG_DEBUG("</OnHeartBeatWarning>");
}

void CTPMdHandler::OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspUserLogin>");
    if (pRspUserLogin)
    {
        SPDLOG_DEBUG("\tTradingDay [{}]", pRspUserLogin->TradingDay);
        SPDLOG_DEBUG("\tLoginTime [{}]", pRspUserLogin->LoginTime);
        SPDLOG_DEBUG("\tBrokerID [{}]", pRspUserLogin->BrokerID);
        SPDLOG_DEBUG("\tUserID [{}]", pRspUserLogin->UserID);
        SPDLOG_DEBUG("\tSystemName [{}]", pRspUserLogin->SystemName);
        SPDLOG_DEBUG("\tMaxOrderRef [{}]", pRspUserLogin->MaxOrderRef);
        SPDLOG_DEBUG("\tSHFETime [{}]", pRspUserLogin->SHFETime);
        SPDLOG_DEBUG("\tDCETime [{}]", pRspUserLogin->DCETime);
        SPDLOG_DEBUG("\tCZCETime [{}]", pRspUserLogin->CZCETime);
        SPDLOG_DEBUG("\tFFEXTime [{}]", pRspUserLogin->FFEXTime);
        SPDLOG_DEBUG("\tINETime [{}]", pRspUserLogin->INETime);
        SPDLOG_DEBUG("\tSysVersion [{}]", pRspUserLogin->SysVersion);
        SPDLOG_DEBUG("\tGFEXTime [{}]", pRspUserLogin->GFEXTime);
        SPDLOG_DEBUG("\tFrontID [{}]", pRspUserLogin->FrontID);
        SPDLOG_DEBUG("\tSessionID [{}]", pRspUserLogin->SessionID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorMsg [{}] ErrorID [{}]", pRspInfo->ErrorMsg, pRspInfo->ErrorID);
        d->m_pusher.send("MdLoginSuccess");
    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspUserLogin>");
};

void CTPMdHandler::OnRspUserLogout(CThostFtdcUserLogoutField* pUserLogout, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspUserLogout>");
    if (pUserLogout)
    {
        SPDLOG_DEBUG("\tBrokerID [{}]", pUserLogout->BrokerID);
        SPDLOG_DEBUG("\tUserID [{}]", pUserLogout->UserID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID);
    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspUserLogout>");
};

///请求查询组播合约响应
void CTPMdHandler::OnRspQryMulticastInstrument(CThostFtdcMulticastInstrumentField* pMulticastInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspQryMulticastInstrument>");
    if (pMulticastInstrument)
    {
        SPDLOG_DEBUG("\tTopicID [{}]", pMulticastInstrument->TopicID);
        SPDLOG_DEBUG("\tInstrumentNo [{}]", pMulticastInstrument->InstrumentNo);
        SPDLOG_DEBUG("\tCodePrice [{}]", pMulticastInstrument->CodePrice);
        SPDLOG_DEBUG("\tVolumeMultiple [{}]", pMulticastInstrument->VolumeMultiple);
        SPDLOG_DEBUG("\tPriceTick [{}]", pMulticastInstrument->PriceTick);
        SPDLOG_DEBUG("\tInstrumentID [{}]", pMulticastInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID); 
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        
    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspQryMulticastInstrument>");
}

void CTPMdHandler::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspError>");
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID);
    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspError>");
};

///订阅行情应答
void CTPMdHandler::OnRspSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspSubMarketData>");
    if (pSpecificInstrument)
    {
        SPDLOG_DEBUG("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID);
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspSubMarketData>");
}

///取消订阅行情应答
void CTPMdHandler::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspUnSubMarketData>");
    if (pSpecificInstrument)
    {
        SPDLOG_DEBUG("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID);
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspUnSubMarketData>");
}

///订阅询价应答
void CTPMdHandler::OnRspSubForQuoteRsp(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspSubForQuoteRsp>");
    if (pSpecificInstrument)
    {
        SPDLOG_DEBUG("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID);
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspSubForQuoteRsp>");
}

///取消订阅询价应答
void CTPMdHandler::OnRspUnSubForQuoteRsp(CThostFtdcSpecificInstrumentField* pSpecificInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    SPDLOG_DEBUG("<OnRspUnSubForQuoteRsp>");
    if (pSpecificInstrument)
    {
        SPDLOG_DEBUG("\tInstrumentID [{}]", pSpecificInstrument->InstrumentID);
    }
    if (pRspInfo)
    {
        SPDLOG_DEBUG("\tErrorID [{}]", pRspInfo->ErrorID);
        SPDLOG_DEBUG("\tErrorMsg [{}]", pRspInfo->ErrorMsg);

    }
    SPDLOG_DEBUG("\tnRequestID [{}]", nRequestID);
    SPDLOG_DEBUG("\tbIsLast [{}]", bIsLast);
    SPDLOG_DEBUG("</OnRspUnSubForQuoteRsp>");
}

///深度行情通知
void CTPMdHandler::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pMarketData)
{
    if (pMarketData)
    {
        spdlog::debug("\tTradingDay [{}]", pMarketData->TradingDay);
        spdlog::debug("\tExchangeID [{}]", pMarketData->ExchangeID);
        spdlog::debug("\tLastPrice [{}]", pMarketData->LastPrice);
        spdlog::debug("\tPreSettlementPrice [{}]", pMarketData->PreSettlementPrice);
        spdlog::debug("\tPreClosePrice [{}]", pMarketData->PreClosePrice);
        spdlog::debug("\tPreOpenInterest [{}]", pMarketData->PreOpenInterest);
        spdlog::debug("\tOpenPrice [{}]", pMarketData->OpenPrice);
        spdlog::debug("\tHighestPrice [{}]", pMarketData->HighestPrice);
        spdlog::debug("\tLowestPrice [{}]", pMarketData->LowestPrice);
        spdlog::debug("\tVolume [{}]", pMarketData->Volume);
        spdlog::debug("\tTurnover [{}]", pMarketData->Turnover);
        spdlog::debug("\tOpenInterest [{}]", pMarketData->OpenInterest);
        spdlog::debug("\tClosePrice [{}]", pMarketData->ClosePrice);
        spdlog::debug("\tSettlementPrice [{}]", pMarketData->SettlementPrice);
        spdlog::debug("\tUpperLimitPrice [{}]", pMarketData->UpperLimitPrice);
        spdlog::debug("\tLowerLimitPrice [{}]", pMarketData->LowerLimitPrice);
        spdlog::debug("\tPreDelta [{}]", pMarketData->PreDelta);
        spdlog::debug("\tCurrDelta [{}]", pMarketData->CurrDelta);
        spdlog::debug("\tUpdateTime [{}]", pMarketData->UpdateTime);
        spdlog::debug("\tUpdateMillisec [{}]", pMarketData->UpdateMillisec);
        spdlog::debug("\tBidPrice1 [{}]", pMarketData->BidPrice1);
        spdlog::debug("\tBidVolume1 [{}]", pMarketData->BidVolume1);
        spdlog::debug("\tAskPrice1 [{}]", pMarketData->AskPrice1);
        spdlog::debug("\tAskVolume1 [{}]", pMarketData->AskVolume1);
        spdlog::debug("\tBidPrice2 [{}]", pMarketData->BidPrice2);
        spdlog::debug("\tBidVolume2 [{}]", pMarketData->BidVolume2);
        spdlog::debug("\tAskPrice2 [{}]", pMarketData->AskPrice2);
        spdlog::debug("\tAskVolume2 [{}]", pMarketData->AskVolume2);
        spdlog::debug("\tBidPrice3 [{}]", pMarketData->BidPrice3);
        spdlog::debug("\tBidVolume3 [{}]", pMarketData->BidVolume3);
        spdlog::debug("\tAskPrice3 [{}]", pMarketData->AskPrice3);
        spdlog::debug("\tAskVolume3 [{}]", pMarketData->AskVolume3);
        spdlog::debug("\tBidPrice4 [{}]", pMarketData->BidPrice4);
        spdlog::debug("\tBidVolume4 [{}]", pMarketData->BidVolume4);
        spdlog::debug("\tAskPrice4 [{}]", pMarketData->AskPrice4);
        spdlog::debug("\tAskVolume4 [{}]", pMarketData->AskVolume4);
        spdlog::debug("\tBidPrice5 [{}]", pMarketData->BidPrice5);
        spdlog::debug("\tBidVolume5 [{}]", pMarketData->BidVolume5);
        spdlog::debug("\tAskPrice5 [{}]", pMarketData->AskPrice5);
        spdlog::debug("\tAskVolume5 [{}]", pMarketData->AskVolume5);
        spdlog::debug("\tAveragePrice [{}]", pMarketData->AveragePrice);
        spdlog::debug("\tActionDay [{}]", pMarketData->ActionDay);
        spdlog::debug("\tInstrumentID [{}]", pMarketData->InstrumentID);
        spdlog::debug("\tExchangeInstID [{}]", pMarketData->ExchangeInstID);
        spdlog::debug("\tBandingUpperPrice [{}]", pMarketData->BandingUpperPrice);
        spdlog::debug("\tBandingLowerPrice [{}]", pMarketData->BandingLowerPrice);
    }

    if (!pMarketData) return;

    MdPacket pkt;
    pkt.type = MdPacket::DEPTH;
    pkt.len = sizeof(*pMarketData);
    pkt.data = *pMarketData; // 直接拷贝
    if (!g_mdQueue.Push(pkt))
        SPDLOG_WARN("Md queue full, drop {}", pMarketData->InstrumentID);

}

void CTPMdHandler::OnRtnForQuoteRsp(CThostFtdcForQuoteRspField* pForQuoteRsp)
{
    SPDLOG_DEBUG("<OnRtnForQuoteRsp>");
    if (pForQuoteRsp)
    {
        SPDLOG_DEBUG("\tTradingDay [{}]", pForQuoteRsp->TradingDay);
        SPDLOG_DEBUG("\treserve1 [{}]", pForQuoteRsp->reserve1);
        SPDLOG_DEBUG("\tForQuoteSysID [{}]", pForQuoteRsp->ForQuoteSysID);
        SPDLOG_DEBUG("\tForQuoteTime [{}]", pForQuoteRsp->ForQuoteTime);
        SPDLOG_DEBUG("\tActionDay [{}]", pForQuoteRsp->ActionDay);
        SPDLOG_DEBUG("\tExchangeID [{}]", pForQuoteRsp->ExchangeID);
        SPDLOG_DEBUG("\tInstrumentID [{}]", pForQuoteRsp->InstrumentID);
    }
    SPDLOG_DEBUG("</OnRtnForQuoteRsp>");
};


CTPMdApi::CTPMdApi(const std::string& flowPath)
    : m_pCfg(nullptr)
{
    if (!fs::exists(flowPath))
    {
        fs::create_directories(flowPath);
    }
    m_api = CThostFtdcMdApi::CreateFtdcMdApi(flowPath.c_str());

    m_spi = new CTPMdHandler(); // 保证生命周期
    m_api->RegisterSpi(m_spi);

    SPDLOG_INFO("CreateFtdcMdApi flowPath={} version={}", flowPath.c_str(), m_api->GetApiVersion());
}

CTPMdApi::~CTPMdApi()
{
    if (m_api)
    {
        m_api->Release();
        m_api = nullptr;
    }

    if (m_spi)
    {
        delete m_spi;
        m_spi = nullptr;
    }
}

void CTPMdApi::Init()
{
    // 创建并注册行情回调处理器
    if (m_api)
    {
        const auto& port = m_pCfg->GetTrickPort();
        for (auto ip : m_pCfg->GetIPList())
        {
            string addr = "tcp://" + ip + ":" + port;
            m_api->RegisterFront(const_cast<char*>(addr.c_str()));
        }
        
        m_api->Init();
        SPDLOG_INFO("CTPMdApi::Init 完成注册SPI并初始化API");
    }
    else
    {
        SPDLOG_ERROR("CTPMdApi::Init m_api为空，无法初始化");
    }
}

void CTPMdApi::SetConfig(const std::shared_ptr<Config>& cfg)
{
    m_pCfg = cfg;
}

void CTPMdApi::Login()
{
    if (!m_api)
    {
        SPDLOG_ERROR("CTPMdApi::Login m_api为空，无法登录");
        return;
    }

    // 构造登录请求
    CThostFtdcReqUserLoginField reqLogin = {};
    strncpy(reqLogin.BrokerID, m_pCfg->GetBrokerID().c_str(), sizeof(reqLogin.BrokerID) - 1);
    strncpy(reqLogin.UserID, m_pCfg->GetUserID().c_str(), sizeof(reqLogin.UserID) - 1);
    strncpy(reqLogin.Password, m_pCfg->GetPassword().c_str(), sizeof(reqLogin.Password) - 1);

    int reqId = 1; // 可自定义递增
    int ret = m_api->ReqUserLogin(&reqLogin, reqId);
    SPDLOG_INFO("CTPMdApi::Login 发起登录请求，BrokerID={}, UserID={}, 返回值={}", reqLogin.BrokerID, reqLogin.UserID, ret);
}

void CTPMdApi::Subscribe(const std::vector<std::string>& vecInstrId)
{
    SPDLOG_DEBUG("trading date:{}", m_api->GetTradingDay());
    if (!m_api)
    {
        SPDLOG_ERROR("CTPMdApi::Subscribe m_api为空，无法订阅行情");
        return;
    }

    if (vecInstrId.empty())
    {
        SPDLOG_WARN("CTPMdApi::Subscribe 合约ID列表为空");
        return;
    }

    // 构造合约ID数组
    std::vector<char*> instrIds;
    for (const auto& id : vecInstrId)
    {
        instrIds.push_back(const_cast<char*>(id.c_str()));
    }

    int ret = m_api->SubscribeMarketData(instrIds.data(), static_cast<int>(instrIds.size()));
    SPDLOG_INFO("CTPMdApi::Subscribe 订阅行情，合约数量={}, 返回值={}", instrIds.size(), ret);

    ret = m_api->SubscribeForQuoteRsp(instrIds.data(), static_cast<int>(instrIds.size()));
    SPDLOG_INFO("CTPMdApi::Subscribe 订阅询价，合约数量={}, 返回值={}", instrIds.size(), ret);
}

// 查询合约信息
void CTPMdApi::QryInstrument(const char* instrumentId)
{
    //m_api->ReqQryMulticastInstrument(nullptr, 0);
}
