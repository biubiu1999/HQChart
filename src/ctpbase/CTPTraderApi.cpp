#include "CTPTraderApi.h"

#include "MarketDataMessage.h"
#include "Config.h"

#include <zmq.hpp>

#include <filesystem>
#include <spdlog/spdlog.h>

namespace fs = std::filesystem;

class CTPTraderHandlerPrivate
{
public:
    CTPTraderHandlerPrivate();
    ~CTPTraderHandlerPrivate();
    void Send(const std::string_view& msg);

public:
    zmq::context_t m_context;
    zmq::socket_t m_publisher;
    ZmqPush m_pusher;
    bool m_inited;
};

CTPTraderHandlerPrivate::CTPTraderHandlerPrivate()
    : m_context(1)
    , m_publisher(m_context, zmq::socket_type::pub)
    , m_pusher(m_publisher)
    , m_inited(false)
{
    if (!m_inited)
    {
        m_publisher.bind("tcp://127.0.0.1:5556");
        m_inited = true;
    }
}

CTPTraderHandlerPrivate::~CTPTraderHandlerPrivate()
{
    m_publisher.close();
    m_context.close();
}

void CTPTraderHandlerPrivate::Send(const std::string_view& msg)
{
    if (!m_inited) return;
    m_pusher.send("text", msg);
}

//==================== CTPTraderHandler ====================
CTPTraderHandler::CTPTraderHandler()
    :d(new CTPTraderHandlerPrivate())
{

}

CTPTraderHandler::~CTPTraderHandler()
{
    delete d;
}

void CTPTraderHandler::OnFrontConnected()
{
    spdlog::debug("[CTPTraderHandler] OnFrontConnected");

    d->Send("TraderConnected");

    spdlog::debug("</OnFrontConnected>");
}

void CTPTraderHandler::OnFrontDisconnected(int nReason)
{
    
    std::string err_str = "";
    if (nReason == 0x1001)
    {
        err_str = "网络读失败";
    }
    else if(nReason == 0x1002)
    {
        err_str = "网络写失败";
    }
    else if(nReason == 0x2001)
    {
        err_str = "接收心跳超时";
    }
    else if(nReason == 0x2002)
    {
        err_str = "发送心跳失败";
    }
    else if(nReason == 0x2003)
    {
        err_str = "收到错误报文";
    }

    spdlog::warn("[CTPTraderHandler] OnFrontDisconnected, reason={}:{}", nReason, err_str);
}

void CTPTraderHandler::OnHeartBeatWarning(int nTimeLapse)
{
    spdlog::warn("[CTPTraderHandler] OnHeartBeatWarning, lapse={}", nTimeLapse);
}

void CTPTraderHandler::OnRspAuthenticate( CThostFtdcRspAuthenticateField* pRspAuth,
    CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[CTPTraderHandler] Auth failed: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
    else
    {
        spdlog::info("[CTPTraderHandler] Authenticate success");
        d->Send("TraderAuthenticated");
    }
}

void CTPTraderHandler::OnRspUserLogin( CThostFtdcRspUserLoginField* pRspLogin,
    CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[CTPTraderHandler] Login failed: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
    else if (pRspLogin)
    {
        spdlog::info("[CTPTraderHandler] Login success: TradingDay={}, UserID={}, SessionID={}",
            pRspLogin->TradingDay,
            pRspLogin->UserID,
            pRspLogin->SessionID);

        d->Send("TraderLogin");
    }
}

void CTPTraderHandler::OnRspUserLogout( CThostFtdcUserLogoutField* pLogout,
    CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[CTPTraderHandler] Logout failed: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
    else
    {
        spdlog::info("[CTPTraderHandler] Logout success");
    }
}

///用户口令更新请求响应
void CTPTraderHandler::OnRspUserPasswordUpdate(CThostFtdcUserPasswordUpdateField* pUserPasswordUpdate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{

}

///资金账户口令更新请求响应
void CTPTraderHandler::OnRspTradingAccountPasswordUpdate(CThostFtdcTradingAccountPasswordUpdateField* pTradingAccountPasswordUpdate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///查询用户当前支持的认证模式的回复
void CTPTraderHandler::OnRspUserAuthMethod(CThostFtdcRspUserAuthMethodField* pRspUserAuthMethod, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///获取图形验证码请求的回复
void CTPTraderHandler::OnRspGenUserCaptcha(CThostFtdcRspGenUserCaptchaField* pRspGenUserCaptcha, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///获取短信验证码请求的回复
void CTPTraderHandler::OnRspGenUserText(CThostFtdcRspGenUserTextField* pRspGenUserText, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报单录入请求响应
void CTPTraderHandler::OnRspOrderInsert(CThostFtdcInputOrderField* pInputOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[Handler] order insert fail {}: {}", pRspInfo->ErrorID, pRspInfo->ErrorMsg);
        return;
    }

    if (!pInputOrder) return;
    if(d->m_inited) d->m_pusher.send("rsporder", *pInputOrder);
}

///预埋单录入请求响应
void CTPTraderHandler::OnRspParkedOrderInsert(CThostFtdcParkedOrderField* pParkedOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///预埋撤单录入请求响应
void CTPTraderHandler::OnRspParkedOrderAction(CThostFtdcParkedOrderActionField* pParkedOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报单操作请求响应
void CTPTraderHandler::OnRspOrderAction(CThostFtdcInputOrderActionField* pInputOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///查询最大报单数量响应
void CTPTraderHandler::OnRspQryMaxOrderVolume(CThostFtdcQryMaxOrderVolumeField* pQryMaxOrderVolume, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者结算结果确认响应
void CTPTraderHandler::OnRspSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField* pSettlementInfoConfirm, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///删除预埋单响应
void CTPTraderHandler::OnRspRemoveParkedOrder(CThostFtdcRemoveParkedOrderField* pRemoveParkedOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///删除预埋撤单响应
void CTPTraderHandler::OnRspRemoveParkedOrderAction(CThostFtdcRemoveParkedOrderActionField* pRemoveParkedOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///执行宣告录入请求响应
void CTPTraderHandler::OnRspExecOrderInsert(CThostFtdcInputExecOrderField* pInputExecOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///执行宣告操作请求响应
void CTPTraderHandler::OnRspExecOrderAction(CThostFtdcInputExecOrderActionField* pInputExecOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///询价录入请求响应
void CTPTraderHandler::OnRspForQuoteInsert(CThostFtdcInputForQuoteField* pInputForQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报价录入请求响应
void CTPTraderHandler::OnRspQuoteInsert(CThostFtdcInputQuoteField* pInputQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报价操作请求响应
void CTPTraderHandler::OnRspQuoteAction(CThostFtdcInputQuoteActionField* pInputQuoteAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///批量报单操作请求响应
void CTPTraderHandler::OnRspBatchOrderAction(CThostFtdcInputBatchOrderActionField* pInputBatchOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期权自对冲录入请求响应
void CTPTraderHandler::OnRspOptionSelfCloseInsert(CThostFtdcInputOptionSelfCloseField* pInputOptionSelfClose, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期权自对冲操作请求响应
void CTPTraderHandler::OnRspOptionSelfCloseAction(CThostFtdcInputOptionSelfCloseActionField* pInputOptionSelfCloseAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///申请组合录入请求响应
void CTPTraderHandler::OnRspCombActionInsert(CThostFtdcInputCombActionField* pInputCombAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询报单响应
void CTPTraderHandler::OnRspQryOrder(CThostFtdcOrderField* pOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (!pOrder) return;
    if(d->m_inited) d->m_pusher.send("qryorder", *pOrder);
}

///请求查询成交响应
void CTPTraderHandler::OnRspQryTrade(CThostFtdcTradeField* pTrade, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (!pTrade) return;
    if(d->m_inited) d->m_pusher.send("qrytrade", *pTrade);
}

///请求查询投资者持仓响应
void CTPTraderHandler::OnRspQryInvestorPosition(CThostFtdcInvestorPositionField* pInvestorPosition, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (!pInvestorPosition) return;
    if(d->m_inited) d->m_pusher.send("qrypos", *pInvestorPosition);
}

///请求查询资金账户响应
void CTPTraderHandler::OnRspQryTradingAccount(CThostFtdcTradingAccountField* pTradingAccount, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (!pTradingAccount) return;
    if(d->m_inited) d->m_pusher.send("qryaccount", *pTradingAccount);
}

///请求查询投资者响应
void CTPTraderHandler::OnRspQryInvestor(CThostFtdcInvestorField* pInvestor, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易编码响应
void CTPTraderHandler::OnRspQryTradingCode(CThostFtdcTradingCodeField* pTradingCode, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询合约保证金率响应
void CTPTraderHandler::OnRspQryInstrumentMarginRate(CThostFtdcInstrumentMarginRateField* pInstrumentMarginRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (bIsLast) { /* 可选 */ }
    if (!pInstrumentMarginRate) return;
    if(d->m_inited) d->m_pusher.send("qrymargin", *pInstrumentMarginRate);
}

///请求查询合约手续费率响应
void CTPTraderHandler::OnRspQryInstrumentCommissionRate(CThostFtdcInstrumentCommissionRateField* pInstrumentCommissionRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (bIsLast) { /* 可选 */ }
    if (!pInstrumentCommissionRate) return;
    if (d->m_inited) d->m_pusher.send("qrycommission", *pInstrumentCommissionRate);
    
}

///请求查询交易所响应
void CTPTraderHandler::OnRspQryExchange(CThostFtdcExchangeField* pExchange, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询产品响应
void CTPTraderHandler::OnRspQryProduct(CThostFtdcProductField* pProduct, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询合约响应
void CTPTraderHandler::OnRspQryInstrument(CThostFtdcInstrumentField* pInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0) return;
    if (bIsLast) { /* 可选：发一个空包标记结束 */ }
    if (!pInstrument) return;
    if(d->m_inited) d->m_pusher.send("qryinstrument", *pInstrument);
}

///请求查询行情响应
void CTPTraderHandler::OnRspQryDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易员报盘机响应
void CTPTraderHandler::OnRspQryTraderOffer(CThostFtdcTraderOfferField* pTraderOffer, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者结算结果响应
void CTPTraderHandler::OnRspQrySettlementInfo(CThostFtdcSettlementInfoField* pSettlementInfo, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询转帐银行响应
void CTPTraderHandler::OnRspQryTransferBank(CThostFtdcTransferBankField* pTransferBank, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者持仓明细响应
void CTPTraderHandler::OnRspQryInvestorPositionDetail(CThostFtdcInvestorPositionDetailField* pInvestorPositionDetail, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询客户通知响应
void CTPTraderHandler::OnRspQryNotice(CThostFtdcNoticeField* pNotice, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询结算信息确认响应
void CTPTraderHandler::OnRspQrySettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField* pSettlementInfoConfirm, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者持仓明细响应
void CTPTraderHandler::OnRspQryInvestorPositionCombineDetail(CThostFtdcInvestorPositionCombineDetailField* pInvestorPositionCombineDetail, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///查询保证金监管系统经纪公司资金账户密钥响应
void CTPTraderHandler::OnRspQryCFMMCTradingAccountKey(CThostFtdcCFMMCTradingAccountKeyField* pCFMMCTradingAccountKey, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询仓单折抵信息响应
void CTPTraderHandler::OnRspQryEWarrantOffset(CThostFtdcEWarrantOffsetField* pEWarrantOffset, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者品种/跨品种保证金响应
void CTPTraderHandler::OnRspQryInvestorProductGroupMargin(CThostFtdcInvestorProductGroupMarginField* pInvestorProductGroupMargin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易所保证金率响应
void CTPTraderHandler::OnRspQryExchangeMarginRate(CThostFtdcExchangeMarginRateField* pExchangeMarginRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易所调整保证金率响应
void CTPTraderHandler::OnRspQryExchangeMarginRateAdjust(CThostFtdcExchangeMarginRateAdjustField* pExchangeMarginRateAdjust, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询汇率响应
void CTPTraderHandler::OnRspQryExchangeRate(CThostFtdcExchangeRateField* pExchangeRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询二级代理操作员银期权限响应
void CTPTraderHandler::OnRspQrySecAgentACIDMap(CThostFtdcSecAgentACIDMapField* pSecAgentACIDMap, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询产品报价汇率
void CTPTraderHandler::OnRspQryProductExchRate(CThostFtdcProductExchRateField* pProductExchRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询产品组
void CTPTraderHandler::OnRspQryProductGroup(CThostFtdcProductGroupField* pProductGroup, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询做市商合约手续费率响应
void CTPTraderHandler::OnRspQryMMInstrumentCommissionRate(CThostFtdcMMInstrumentCommissionRateField* pMMInstrumentCommissionRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询做市商期权合约手续费响应
void CTPTraderHandler::OnRspQryMMOptionInstrCommRate(CThostFtdcMMOptionInstrCommRateField* pMMOptionInstrCommRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询报单手续费响应
void CTPTraderHandler::OnRspQryInstrumentOrderCommRate(CThostFtdcInstrumentOrderCommRateField* pInstrumentOrderCommRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询资金账户响应
void CTPTraderHandler::OnRspQrySecAgentTradingAccount(CThostFtdcTradingAccountField* pTradingAccount, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询二级代理商资金校验模式响应
void CTPTraderHandler::OnRspQrySecAgentCheckMode(CThostFtdcSecAgentCheckModeField* pSecAgentCheckMode, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询二级代理商信息响应
void CTPTraderHandler::OnRspQrySecAgentTradeInfo(CThostFtdcSecAgentTradeInfoField* pSecAgentTradeInfo, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询期权交易成本响应
void CTPTraderHandler::OnRspQryOptionInstrTradeCost(CThostFtdcOptionInstrTradeCostField* pOptionInstrTradeCost, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询期权合约手续费响应
void CTPTraderHandler::OnRspQryOptionInstrCommRate(CThostFtdcOptionInstrCommRateField* pOptionInstrCommRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询执行宣告响应
void CTPTraderHandler::OnRspQryExecOrder(CThostFtdcExecOrderField* pExecOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询询价响应
void CTPTraderHandler::OnRspQryForQuote(CThostFtdcForQuoteField* pForQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询报价响应
void CTPTraderHandler::OnRspQryQuote(CThostFtdcQuoteField* pQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询期权自对冲响应
void CTPTraderHandler::OnRspQryOptionSelfClose(CThostFtdcOptionSelfCloseField* pOptionSelfClose, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资单元响应
void CTPTraderHandler::OnRspQryInvestUnit(CThostFtdcInvestUnitField* pInvestUnit, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询组合合约安全系数响应
void CTPTraderHandler::OnRspQryCombInstrumentGuard(CThostFtdcCombInstrumentGuardField* pCombInstrumentGuard, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询申请组合响应
void CTPTraderHandler::OnRspQryCombAction(CThostFtdcCombActionField* pCombAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询转帐流水响应
void CTPTraderHandler::OnRspQryTransferSerial(CThostFtdcTransferSerialField* pTransferSerial, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询银期签约关系响应
void CTPTraderHandler::OnRspQryAccountregister(CThostFtdcAccountregisterField* pAccountregister, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///错误应答
void CTPTraderHandler::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo)
    {
        spdlog::error("[CTPTraderHandler] OnRspError: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
}


///报单通知
void CTPTraderHandler::OnRtnOrder(CThostFtdcOrderField* pOrder)
{
    spdlog::debug("[CTPTraderHandler] OnRtnOrder:");
    if (!pOrder) return;

    if(d->m_inited) d->m_pusher.send("rtnorder", *pOrder);
}

///成交通知
void CTPTraderHandler::OnRtnTrade(CThostFtdcTradeField* pTrade)
{
    if (!pTrade) return;
    if(d->m_inited) d->m_pusher.send("rtntrade", *pTrade);
}

///报单录入错误回报
void CTPTraderHandler::OnErrRtnOrderInsert(CThostFtdcInputOrderField* pInputOrder, CThostFtdcRspInfoField* pRspInfo)
{

}

///报单操作错误回报
void CTPTraderHandler::OnErrRtnOrderAction(CThostFtdcOrderActionField* pOrderAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///合约交易状态通知
void CTPTraderHandler::OnRtnInstrumentStatus(CThostFtdcInstrumentStatusField* pInstrumentStatus)
{
}

///交易所公告通知
void CTPTraderHandler::OnRtnBulletin(CThostFtdcBulletinField* pBulletin)
{
}

///交易通知
void CTPTraderHandler::OnRtnTradingNotice(CThostFtdcTradingNoticeInfoField* pTradingNoticeInfo)
{
}

///提示条件单校验错误
void CTPTraderHandler::OnRtnErrorConditionalOrder(CThostFtdcErrorConditionalOrderField* pErrorConditionalOrder)
{
}

///执行宣告通知
void CTPTraderHandler::OnRtnExecOrder(CThostFtdcExecOrderField* pExecOrder)
{
}

///执行宣告录入错误回报
void CTPTraderHandler::OnErrRtnExecOrderInsert(CThostFtdcInputExecOrderField* pInputExecOrder, CThostFtdcRspInfoField* pRspInfo)
{
}

///执行宣告操作错误回报
void CTPTraderHandler::OnErrRtnExecOrderAction(CThostFtdcExecOrderActionField* pExecOrderAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///询价录入错误回报
void CTPTraderHandler::OnErrRtnForQuoteInsert(CThostFtdcInputForQuoteField* pInputForQuote, CThostFtdcRspInfoField* pRspInfo)
{
}

///报价通知
void CTPTraderHandler::OnRtnQuote(CThostFtdcQuoteField* pQuote)
{
}

///报价录入错误回报
void CTPTraderHandler::OnErrRtnQuoteInsert(CThostFtdcInputQuoteField* pInputQuote, CThostFtdcRspInfoField* pRspInfo)
{
}

///报价操作错误回报
void CTPTraderHandler::OnErrRtnQuoteAction(CThostFtdcQuoteActionField* pQuoteAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///询价通知
void CTPTraderHandler::OnRtnForQuoteRsp(CThostFtdcForQuoteRspField* pForQuoteRsp)
{
}

///保证金监控中心用户令牌
void CTPTraderHandler::OnRtnCFMMCTradingAccountToken(CThostFtdcCFMMCTradingAccountTokenField* pCFMMCTradingAccountToken)
{
}

///批量报单操作错误回报
void CTPTraderHandler::OnErrRtnBatchOrderAction(CThostFtdcBatchOrderActionField* pBatchOrderAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///期权自对冲通知
void CTPTraderHandler::OnRtnOptionSelfClose(CThostFtdcOptionSelfCloseField* pOptionSelfClose)
{
}

///期权自对冲录入错误回报
void CTPTraderHandler::OnErrRtnOptionSelfCloseInsert(CThostFtdcInputOptionSelfCloseField* pInputOptionSelfClose, CThostFtdcRspInfoField* pRspInfo)
{
}

///期权自对冲操作错误回报
void CTPTraderHandler::OnErrRtnOptionSelfCloseAction(CThostFtdcOptionSelfCloseActionField* pOptionSelfCloseAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///申请组合通知
void CTPTraderHandler::OnRtnCombAction(CThostFtdcCombActionField* pCombAction)
{
}

///申请组合录入错误回报
void CTPTraderHandler::OnErrRtnCombActionInsert(CThostFtdcInputCombActionField* pInputCombAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///请求查询签约银行响应
void CTPTraderHandler::OnRspQryContractBank(CThostFtdcContractBankField* pContractBank, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询预埋单响应
void CTPTraderHandler::OnRspQryParkedOrder(CThostFtdcParkedOrderField* pParkedOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询预埋撤单响应
void CTPTraderHandler::OnRspQryParkedOrderAction(CThostFtdcParkedOrderActionField* pParkedOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易通知响应
void CTPTraderHandler::OnRspQryTradingNotice(CThostFtdcTradingNoticeField* pTradingNotice, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询经纪公司交易参数响应
void CTPTraderHandler::OnRspQryBrokerTradingParams(CThostFtdcBrokerTradingParamsField* pBrokerTradingParams, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询经纪公司交易算法响应
void CTPTraderHandler::OnRspQryBrokerTradingAlgos(CThostFtdcBrokerTradingAlgosField* pBrokerTradingAlgos, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询监控中心用户令牌
void CTPTraderHandler::OnRspQueryCFMMCTradingAccountToken(CThostFtdcQueryCFMMCTradingAccountTokenField* pQueryCFMMCTradingAccountToken, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///银行发起银行资金转期货通知
void CTPTraderHandler::OnRtnFromBankToFutureByBank(CThostFtdcRspTransferField* pRspTransfer)
{
}

///银行发起期货资金转银行通知
void CTPTraderHandler::OnRtnFromFutureToBankByBank(CThostFtdcRspTransferField* pRspTransfer)
{
}

///银行发起冲正银行转期货通知
void CTPTraderHandler::OnRtnRepealFromBankToFutureByBank(CThostFtdcRspRepealField* pRspRepeal)
{
}

///银行发起冲正期货转银行通知
void CTPTraderHandler::OnRtnRepealFromFutureToBankByBank(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起银行资金转期货通知
void CTPTraderHandler::OnRtnFromBankToFutureByFuture(CThostFtdcRspTransferField* pRspTransfer)
{
}

///期货发起期货资金转银行通知
void CTPTraderHandler::OnRtnFromFutureToBankByFuture(CThostFtdcRspTransferField* pRspTransfer)
{
}

///系统运行时期货端手工发起冲正银行转期货请求，银行处理完毕后报盘发回的通知
void CTPTraderHandler::OnRtnRepealFromBankToFutureByFutureManual(CThostFtdcRspRepealField* pRspRepeal)
{
}

///系统运行时期货端手工发起冲正期货转银行请求，银行处理完毕后报盘发回的通知
void CTPTraderHandler::OnRtnRepealFromFutureToBankByFutureManual(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起查询银行余额通知
void CTPTraderHandler::OnRtnQueryBankBalanceByFuture(CThostFtdcNotifyQueryAccountField* pNotifyQueryAccount)
{
}

///期货发起银行资金转期货错误回报
void CTPTraderHandler::OnErrRtnBankToFutureByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo)
{
}

///期货发起期货资金转银行错误回报
void CTPTraderHandler::OnErrRtnFutureToBankByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo)
{
}

///系统运行时期货端手工发起冲正银行转期货错误回报
void CTPTraderHandler::OnErrRtnRepealBankToFutureByFutureManual(CThostFtdcReqRepealField* pReqRepeal, CThostFtdcRspInfoField* pRspInfo)
{
}

///系统运行时期货端手工发起冲正期货转银行错误回报
void CTPTraderHandler::OnErrRtnRepealFutureToBankByFutureManual(CThostFtdcReqRepealField* pReqRepeal, CThostFtdcRspInfoField* pRspInfo)
{
}

///期货发起查询银行余额错误回报
void CTPTraderHandler::OnErrRtnQueryBankBalanceByFuture(CThostFtdcReqQueryAccountField* pReqQueryAccount, CThostFtdcRspInfoField* pRspInfo)
{
}

///期货发起冲正银行转期货请求，银行处理完毕后报盘发回的通知
void CTPTraderHandler::OnRtnRepealFromBankToFutureByFuture(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起冲正期货转银行请求，银行处理完毕后报盘发回的通知
void CTPTraderHandler::OnRtnRepealFromFutureToBankByFuture(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起银行资金转期货应答
void CTPTraderHandler::OnRspFromBankToFutureByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期货发起期货资金转银行应答
void CTPTraderHandler::OnRspFromFutureToBankByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期货发起查询银行余额应答
void CTPTraderHandler::OnRspQueryBankAccountMoneyByFuture(CThostFtdcReqQueryAccountField* pReqQueryAccount, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///银行发起银期开户通知
void CTPTraderHandler::OnRtnOpenAccountByBank(CThostFtdcOpenAccountField* pOpenAccount)
{
}

///银行发起银期销户通知
void CTPTraderHandler::OnRtnCancelAccountByBank(CThostFtdcCancelAccountField* pCancelAccount)
{
}

///银行发起变更银行账号通知
void CTPTraderHandler::OnRtnChangeAccountByBank(CThostFtdcChangeAccountField* pChangeAccount)
{
}

///请求查询分类合约响应
void CTPTraderHandler::OnRspQryClassifiedInstrument(CThostFtdcInstrumentField* pInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求组合优惠比例响应
void CTPTraderHandler::OnRspQryCombPromotionParam(CThostFtdcCombPromotionParamField* pCombPromotionParam, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者风险结算持仓查询响应
void CTPTraderHandler::OnRspQryRiskSettleInvstPosition(CThostFtdcRiskSettleInvstPositionField* pRiskSettleInvstPosition, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///风险结算产品查询响应
void CTPTraderHandler::OnRspQryRiskSettleProductStatus(CThostFtdcRiskSettleProductStatusField* pRiskSettleProductStatus, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM期货合约参数查询响应
void CTPTraderHandler::OnRspQrySPBMFutureParameter(CThostFtdcSPBMFutureParameterField* pSPBMFutureParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM期权合约参数查询响应
void CTPTraderHandler::OnRspQrySPBMOptionParameter(CThostFtdcSPBMOptionParameterField* pSPBMOptionParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM品种内对锁仓折扣参数查询响应
void CTPTraderHandler::OnRspQrySPBMIntraParameter(CThostFtdcSPBMIntraParameterField* pSPBMIntraParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM跨品种抵扣参数查询响应
void CTPTraderHandler::OnRspQrySPBMInterParameter(CThostFtdcSPBMInterParameterField* pSPBMInterParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM组合保证金套餐查询响应
void CTPTraderHandler::OnRspQrySPBMPortfDefinition(CThostFtdcSPBMPortfDefinitionField* pSPBMPortfDefinition, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者SPBM套餐选择查询响应
void CTPTraderHandler::OnRspQrySPBMInvestorPortfDef(CThostFtdcSPBMInvestorPortfDefField* pSPBMInvestorPortfDef, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者新型组合保证金系数查询响应
void CTPTraderHandler::OnRspQryInvestorPortfMarginRatio(CThostFtdcInvestorPortfMarginRatioField* pInvestorPortfMarginRatio, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者产品SPBM明细查询响应
void CTPTraderHandler::OnRspQryInvestorProdSPBMDetail(CThostFtdcInvestorProdSPBMDetailField* pInvestorProdSPBMDetail, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者商品组SPMM记录查询响应
void CTPTraderHandler::OnRspQryInvestorCommoditySPMMMargin(CThostFtdcInvestorCommoditySPMMMarginField* pInvestorCommoditySPMMMargin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者商品群SPMM记录查询响应
void CTPTraderHandler::OnRspQryInvestorCommodityGroupSPMMMargin(CThostFtdcInvestorCommodityGroupSPMMMarginField* pInvestorCommodityGroupSPMMMargin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPMM合约参数查询响应
void CTPTraderHandler::OnRspQrySPMMInstParam(CThostFtdcSPMMInstParamField* pSPMMInstParam, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPMM产品参数查询响应
void CTPTraderHandler::OnRspQrySPMMProductParam(CThostFtdcSPMMProductParamField* pSPMMProductParam, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}


//==================== CTPTraderApi ====================

CTPTraderApi::CTPTraderApi(const std::string& flowPath)
{
    if (!fs::exists(flowPath))
        fs::create_directories(flowPath);

    m_api = CThostFtdcTraderApi::CreateFtdcTraderApi(flowPath.c_str());
    m_spi = new CTPTraderHandler();
    m_api->RegisterSpi(m_spi);

    spdlog::info("[CTPTraderApi] CreateFtdcTraderApi version={}", m_api->GetApiVersion());
}

CTPTraderApi::~CTPTraderApi()
{
    if (m_api)
    {
        m_api->RegisterSpi(nullptr);
        m_api->Release();
        m_api = nullptr;
    }

    if (m_spi)
    {
        delete m_spi;
        m_spi = nullptr;
    }
}

void CTPTraderApi::SetConfig(const std::shared_ptr<Config>& cfg)
{
    m_cfg = cfg;
}

void CTPTraderApi::Init()
{
    if (!m_api || !m_cfg)
    {
        spdlog::error("[CTPTraderApi] Init failed: api or cfg is null");
        return;
    }

    for (const auto& ip : m_cfg->GetIPList())
    {
        std::string addr = "tcp://" + ip + ":" + m_cfg->GetTradePort();
        m_api->RegisterFront(const_cast<char*>(addr.c_str()));
        spdlog::info("[CTPTraderApi] RegisterTradeFront: {}", addr);
    }

    m_api->SubscribePublicTopic(THOST_TERT_RESUME);
    m_api->SubscribePrivateTopic(THOST_TERT_RESUME);
    m_api->Init();
    spdlog::info("[CTPTraderApi] Init done");
}

void CTPTraderApi::Authenticate()
{
    if (!m_api || !m_cfg)
    {
        spdlog::error("[CTPTraderApi] Authenticate failed: api or cfg is null");
        return;
    }

    CThostFtdcReqAuthenticateField auth = {};
    strncpy(auth.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(auth.BrokerID) - 1);
    strncpy(auth.UserID, m_cfg->GetUserID().c_str(), sizeof(auth.UserID) - 1);
    strncpy(auth.AppID, m_cfg->GetAppID().c_str(), sizeof(auth.AppID) - 1);
    strncpy(auth.AuthCode, m_cfg->GetAuthCode().c_str(), sizeof(auth.AuthCode) - 1);

    int ret = m_api->ReqAuthenticate(&auth, 1);
    spdlog::info("[CTPTraderApi] ReqAuthenticate ret={}", ret);
}

void CTPTraderApi::Login()
{
    if (!m_api || !m_cfg)
    {
        spdlog::error("[CTPTraderApi] Login failed: api or cfg is null");
        return;
    }

    CThostFtdcReqUserLoginField login = {};
    strncpy(login.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(login.BrokerID) - 1);
    strncpy(login.UserID, m_cfg->GetUserID().c_str(), sizeof(login.UserID) - 1);
    strncpy(login.Password, m_cfg->GetPassword().c_str(), sizeof(login.Password) - 1);

    int ret = m_api->ReqUserLogin(&login, 2);
    spdlog::info("[CTPTraderApi] ReqUserLogin ret={}", ret);
}

void CTPTraderApi::Logout()
{
    if (!m_api || !m_cfg)
    {
        spdlog::error("[CTPTraderApi] Logout failed: api or cfg is null");
        return;
    }

    CThostFtdcUserLogoutField logout = {};
    strncpy(logout.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(logout.BrokerID) - 1);
    strncpy(logout.UserID, m_cfg->GetUserID().c_str(), sizeof(logout.UserID) - 1);

    int ret = m_api->ReqUserLogout(&logout, 3);
    spdlog::info("[CTPTraderApi] ReqUserLogout ret={}", ret);
}

// ========== 常用交易接口 ==========

int CTPTraderApi::BuyLimit(const std::string& instrument,
    double price,
    int volume,
    const std::string& orderRef)
{
    CThostFtdcInputOrderField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    strncpy(req.OrderRef, orderRef.c_str(), sizeof(req.OrderRef) - 1);

    req.Direction = THOST_FTDC_D_Buy;
    req.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
    req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
    req.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
    req.TimeCondition = THOST_FTDC_TC_GFD;
    req.VolumeCondition = THOST_FTDC_VC_AV;
    req.MinVolume = 1;
    req.ContingentCondition = THOST_FTDC_CC_Immediately;
    req.VolumeTotalOriginal = volume;
    req.LimitPrice = price;

    static int reqID = 1000;
    int ret = m_api->ReqOrderInsert(&req, ++reqID);
    spdlog::info("[CTPTraderApi::BuyLimit] ret={} ref={}", ret, orderRef);
    return ret;
}

int CTPTraderApi::SellLimit(const std::string& instrument,
    double price,
    int volume,
    const std::string& orderRef)
{
    CThostFtdcInputOrderField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    strncpy(req.OrderRef, orderRef.c_str(), sizeof(req.OrderRef) - 1);

    req.Direction = THOST_FTDC_D_Sell;
    req.CombOffsetFlag[0] = THOST_FTDC_OF_CloseToday; // 可改为 CloseYesterday
    req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
    req.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
    req.TimeCondition = THOST_FTDC_TC_GFD;
    req.VolumeCondition = THOST_FTDC_VC_AV;
    req.MinVolume = 1;
    req.ContingentCondition = THOST_FTDC_CC_Immediately;
    req.VolumeTotalOriginal = volume;
    req.LimitPrice = price;

    static int reqID = 2000;
    int ret = m_api->ReqOrderInsert(&req, ++reqID);
    spdlog::info("[CTPTraderApi::SellLimit] ret={} ref={}", ret, orderRef);
    return ret;
}

int CTPTraderApi::BuyMarket(const std::string& instrument,
    int volume,
    const std::string& orderRef)
{
    CThostFtdcInputOrderField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    strncpy(req.OrderRef, orderRef.c_str(), sizeof(req.OrderRef) - 1);

    req.Direction = THOST_FTDC_D_Buy;
    req.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
    req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
    req.OrderPriceType = THOST_FTDC_OPT_AnyPrice; // 市价
    req.TimeCondition = THOST_FTDC_TC_IOC;
    req.VolumeCondition = THOST_FTDC_VC_AV;
    req.MinVolume = 1;
    req.ContingentCondition = THOST_FTDC_CC_Immediately;
    req.VolumeTotalOriginal = volume;

    static int reqID = 3000;
    int ret = m_api->ReqOrderInsert(&req, ++reqID);
    spdlog::info("[CTPTraderApi::BuyMarket] ret={} ref={}", ret, orderRef);
    return ret;
}

int CTPTraderApi::SellMarket(const std::string& instrument,
    int volume,
    const std::string& orderRef)
{
    CThostFtdcInputOrderField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    strncpy(req.OrderRef, orderRef.c_str(), sizeof(req.OrderRef) - 1);

    req.Direction = THOST_FTDC_D_Sell;
    req.CombOffsetFlag[0] = THOST_FTDC_OF_CloseToday;
    req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
    req.OrderPriceType = THOST_FTDC_OPT_AnyPrice;
    req.TimeCondition = THOST_FTDC_TC_IOC;
    req.VolumeCondition = THOST_FTDC_VC_AV;
    req.MinVolume = 1;
    req.ContingentCondition = THOST_FTDC_CC_Immediately;
    req.VolumeTotalOriginal = volume;

    static int reqID = 4000;
    int ret = m_api->ReqOrderInsert(&req, ++reqID);
    spdlog::info("[CTPTraderApi::SellMarket] ret={} ref={}", ret, orderRef);
    return ret;
}

int CTPTraderApi::CancelOrder(const std::string& instrument,
    int frontID,
    int sessionID,
    const std::string& orderRef)
{
    CThostFtdcInputOrderActionField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    strncpy(req.OrderRef, orderRef.c_str(), sizeof(req.OrderRef) - 1);
    req.FrontID = frontID;
    req.SessionID = sessionID;
    req.ActionFlag = THOST_FTDC_AF_Delete;

    static int reqID = 5000;
    int ret = m_api->ReqOrderAction(&req, ++reqID);
    spdlog::info("[CTPTraderApi::CancelOrder] ret={} ref={}", ret, orderRef);
    return ret;
}

void CTPTraderApi::QryOrder()
{
    CThostFtdcQryOrderField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    static int reqID = 6000;
    m_api->ReqQryOrder(&req, ++reqID);
}

void CTPTraderApi::QryTrade()
{
    CThostFtdcQryTradeField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    static int reqID = 7000;
    m_api->ReqQryTrade(&req, ++reqID);
}

void CTPTraderApi::QryPosition()
{
    CThostFtdcQryInvestorPositionField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    static int reqID = 8000;
    m_api->ReqQryInvestorPosition(&req, ++reqID);
}

void CTPTraderApi::QryAccount()
{
    CThostFtdcQryTradingAccountField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    static int reqID = 9000;
    m_api->ReqQryTradingAccount(&req, ++reqID);
}

void CTPTraderApi::QryInstrument(const std::string& instrument)
{
    CThostFtdcQryInstrumentField req{};
    if (!instrument.empty())
        strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    static int reqID = 10000;
    m_api->ReqQryInstrument(&req, ++reqID);
}

void CTPTraderApi::QryCommissionRate(const std::string& instrument)
{
    CThostFtdcQryInstrumentCommissionRateField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    static int reqID = 11000;
    m_api->ReqQryInstrumentCommissionRate(&req, ++reqID);
}

void CTPTraderApi::QryMarginRate(const std::string& instrument)
{
    CThostFtdcQryInstrumentMarginRateField req{};
    strncpy(req.BrokerID, m_cfg->GetBrokerID().c_str(), sizeof(req.BrokerID) - 1);
    strncpy(req.InvestorID, m_cfg->GetUserID().c_str(), sizeof(req.InvestorID) - 1);
    strncpy(req.InstrumentID, instrument.c_str(), sizeof(req.InstrumentID) - 1);
    req.HedgeFlag = THOST_FTDC_HF_Speculation;
    static int reqID = 12000;
    m_api->ReqQryInstrumentMarginRate(&req, ++reqID);
}
