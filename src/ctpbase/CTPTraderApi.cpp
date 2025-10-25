#include "CTPTraderApi.h"

#include <filesystem>
#include <spdlog/spdlog.h>

namespace fs = std::filesystem;

//==================== CTPTradeHandler ====================
CTPTradeHandler::CTPTradeHandler()
    : m_context(1)
    , m_publisher(m_context, zmq::socket_type::pub)
    , inited(false)
{
    if (!inited)
    {
        m_publisher.bind("tcp://127.0.0.1:5556");
        inited = true;
    }
}

CTPTradeHandler::~CTPTradeHandler()
{
    m_publisher.close();
    m_context.close();
}

void CTPTradeHandler::OnFrontConnected()
{
    spdlog::debug("[CTPTradeHandler] OnFrontConnected");

    if (inited)
    {
        zmq::message_t msg("TraderFrontConnected", strlen("TraderFrontConnected"));
        m_publisher.send(msg, zmq::send_flags::none);
    }

    spdlog::debug("</OnFrontConnected>");
}

void CTPTradeHandler::OnFrontDisconnected(int nReason)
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

    spdlog::warn("[CTPTradeHandler] OnFrontDisconnected, reason={}:{}", nReason, err_str);
}

void CTPTradeHandler::OnHeartBeatWarning(int nTimeLapse)
{
    spdlog::warn("[CTPTradeHandler] OnHeartBeatWarning, lapse={}", nTimeLapse);
}

void CTPTradeHandler::OnRspAuthenticate( CThostFtdcRspAuthenticateField* pRspAuth,
    CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[CTPTradeHandler] Auth failed: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
    else
    {
        spdlog::info("[CTPTradeHandler] Authenticate success");
        if (inited)
        {
            zmq::message_t msg("TraderAuthenticated", strlen("TraderAuthenticated"));
            m_publisher.send(msg, zmq::send_flags::none);
        }
    }
}

void CTPTradeHandler::OnRspUserLogin( CThostFtdcRspUserLoginField* pRspLogin,
    CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[CTPTradeHandler] Login failed: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
    else if (pRspLogin)
    {
        spdlog::info("[CTPTradeHandler] Login success: TradingDay={}, UserID={}, SessionID={}",
            pRspLogin->TradingDay,
            pRspLogin->UserID,
            pRspLogin->SessionID);

        if (inited)
        {
            zmq::message_t msg("TraderLoginSuccess", strlen("TraderLoginSuccess"));
            m_publisher.send(msg, zmq::send_flags::none);
        }
    }
}

void CTPTradeHandler::OnRspUserLogout( CThostFtdcUserLogoutField* pLogout,
    CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo && pRspInfo->ErrorID != 0)
    {
        spdlog::error("[CTPTradeHandler] Logout failed: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
    else
    {
        spdlog::info("[CTPTradeHandler] Logout success");
    }
}

///用户口令更新请求响应
void CTPTradeHandler::OnRspUserPasswordUpdate(CThostFtdcUserPasswordUpdateField* pUserPasswordUpdate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{

}

///资金账户口令更新请求响应
void CTPTradeHandler::OnRspTradingAccountPasswordUpdate(CThostFtdcTradingAccountPasswordUpdateField* pTradingAccountPasswordUpdate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///查询用户当前支持的认证模式的回复
void CTPTradeHandler::OnRspUserAuthMethod(CThostFtdcRspUserAuthMethodField* pRspUserAuthMethod, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///获取图形验证码请求的回复
void CTPTradeHandler::OnRspGenUserCaptcha(CThostFtdcRspGenUserCaptchaField* pRspGenUserCaptcha, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///获取短信验证码请求的回复
void CTPTradeHandler::OnRspGenUserText(CThostFtdcRspGenUserTextField* pRspGenUserText, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报单录入请求响应
void CTPTradeHandler::OnRspOrderInsert(CThostFtdcInputOrderField* pInputOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///预埋单录入请求响应
void CTPTradeHandler::OnRspParkedOrderInsert(CThostFtdcParkedOrderField* pParkedOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///预埋撤单录入请求响应
void CTPTradeHandler::OnRspParkedOrderAction(CThostFtdcParkedOrderActionField* pParkedOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报单操作请求响应
void CTPTradeHandler::OnRspOrderAction(CThostFtdcInputOrderActionField* pInputOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///查询最大报单数量响应
void CTPTradeHandler::OnRspQryMaxOrderVolume(CThostFtdcQryMaxOrderVolumeField* pQryMaxOrderVolume, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者结算结果确认响应
void CTPTradeHandler::OnRspSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField* pSettlementInfoConfirm, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///删除预埋单响应
void CTPTradeHandler::OnRspRemoveParkedOrder(CThostFtdcRemoveParkedOrderField* pRemoveParkedOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///删除预埋撤单响应
void CTPTradeHandler::OnRspRemoveParkedOrderAction(CThostFtdcRemoveParkedOrderActionField* pRemoveParkedOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///执行宣告录入请求响应
void CTPTradeHandler::OnRspExecOrderInsert(CThostFtdcInputExecOrderField* pInputExecOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///执行宣告操作请求响应
void CTPTradeHandler::OnRspExecOrderAction(CThostFtdcInputExecOrderActionField* pInputExecOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///询价录入请求响应
void CTPTradeHandler::OnRspForQuoteInsert(CThostFtdcInputForQuoteField* pInputForQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报价录入请求响应
void CTPTradeHandler::OnRspQuoteInsert(CThostFtdcInputQuoteField* pInputQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///报价操作请求响应
void CTPTradeHandler::OnRspQuoteAction(CThostFtdcInputQuoteActionField* pInputQuoteAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///批量报单操作请求响应
void CTPTradeHandler::OnRspBatchOrderAction(CThostFtdcInputBatchOrderActionField* pInputBatchOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期权自对冲录入请求响应
void CTPTradeHandler::OnRspOptionSelfCloseInsert(CThostFtdcInputOptionSelfCloseField* pInputOptionSelfClose, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期权自对冲操作请求响应
void CTPTradeHandler::OnRspOptionSelfCloseAction(CThostFtdcInputOptionSelfCloseActionField* pInputOptionSelfCloseAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///申请组合录入请求响应
void CTPTradeHandler::OnRspCombActionInsert(CThostFtdcInputCombActionField* pInputCombAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询报单响应
void CTPTradeHandler::OnRspQryOrder(CThostFtdcOrderField* pOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询成交响应
void CTPTradeHandler::OnRspQryTrade(CThostFtdcTradeField* pTrade, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者持仓响应
void CTPTradeHandler::OnRspQryInvestorPosition(CThostFtdcInvestorPositionField* pInvestorPosition, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询资金账户响应
void CTPTradeHandler::OnRspQryTradingAccount(CThostFtdcTradingAccountField* pTradingAccount, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者响应
void CTPTradeHandler::OnRspQryInvestor(CThostFtdcInvestorField* pInvestor, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易编码响应
void CTPTradeHandler::OnRspQryTradingCode(CThostFtdcTradingCodeField* pTradingCode, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询合约保证金率响应
void CTPTradeHandler::OnRspQryInstrumentMarginRate(CThostFtdcInstrumentMarginRateField* pInstrumentMarginRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询合约手续费率响应
void CTPTradeHandler::OnRspQryInstrumentCommissionRate(CThostFtdcInstrumentCommissionRateField* pInstrumentCommissionRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易所响应
void CTPTradeHandler::OnRspQryExchange(CThostFtdcExchangeField* pExchange, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询产品响应
void CTPTradeHandler::OnRspQryProduct(CThostFtdcProductField* pProduct, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询合约响应
void CTPTradeHandler::OnRspQryInstrument(CThostFtdcInstrumentField* pInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询行情响应
void CTPTradeHandler::OnRspQryDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易员报盘机响应
void CTPTradeHandler::OnRspQryTraderOffer(CThostFtdcTraderOfferField* pTraderOffer, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者结算结果响应
void CTPTradeHandler::OnRspQrySettlementInfo(CThostFtdcSettlementInfoField* pSettlementInfo, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询转帐银行响应
void CTPTradeHandler::OnRspQryTransferBank(CThostFtdcTransferBankField* pTransferBank, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者持仓明细响应
void CTPTradeHandler::OnRspQryInvestorPositionDetail(CThostFtdcInvestorPositionDetailField* pInvestorPositionDetail, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询客户通知响应
void CTPTradeHandler::OnRspQryNotice(CThostFtdcNoticeField* pNotice, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询结算信息确认响应
void CTPTradeHandler::OnRspQrySettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField* pSettlementInfoConfirm, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者持仓明细响应
void CTPTradeHandler::OnRspQryInvestorPositionCombineDetail(CThostFtdcInvestorPositionCombineDetailField* pInvestorPositionCombineDetail, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///查询保证金监管系统经纪公司资金账户密钥响应
void CTPTradeHandler::OnRspQryCFMMCTradingAccountKey(CThostFtdcCFMMCTradingAccountKeyField* pCFMMCTradingAccountKey, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询仓单折抵信息响应
void CTPTradeHandler::OnRspQryEWarrantOffset(CThostFtdcEWarrantOffsetField* pEWarrantOffset, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资者品种/跨品种保证金响应
void CTPTradeHandler::OnRspQryInvestorProductGroupMargin(CThostFtdcInvestorProductGroupMarginField* pInvestorProductGroupMargin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易所保证金率响应
void CTPTradeHandler::OnRspQryExchangeMarginRate(CThostFtdcExchangeMarginRateField* pExchangeMarginRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易所调整保证金率响应
void CTPTradeHandler::OnRspQryExchangeMarginRateAdjust(CThostFtdcExchangeMarginRateAdjustField* pExchangeMarginRateAdjust, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询汇率响应
void CTPTradeHandler::OnRspQryExchangeRate(CThostFtdcExchangeRateField* pExchangeRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询二级代理操作员银期权限响应
void CTPTradeHandler::OnRspQrySecAgentACIDMap(CThostFtdcSecAgentACIDMapField* pSecAgentACIDMap, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询产品报价汇率
void CTPTradeHandler::OnRspQryProductExchRate(CThostFtdcProductExchRateField* pProductExchRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询产品组
void CTPTradeHandler::OnRspQryProductGroup(CThostFtdcProductGroupField* pProductGroup, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询做市商合约手续费率响应
void CTPTradeHandler::OnRspQryMMInstrumentCommissionRate(CThostFtdcMMInstrumentCommissionRateField* pMMInstrumentCommissionRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询做市商期权合约手续费响应
void CTPTradeHandler::OnRspQryMMOptionInstrCommRate(CThostFtdcMMOptionInstrCommRateField* pMMOptionInstrCommRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询报单手续费响应
void CTPTradeHandler::OnRspQryInstrumentOrderCommRate(CThostFtdcInstrumentOrderCommRateField* pInstrumentOrderCommRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询资金账户响应
void CTPTradeHandler::OnRspQrySecAgentTradingAccount(CThostFtdcTradingAccountField* pTradingAccount, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询二级代理商资金校验模式响应
void CTPTradeHandler::OnRspQrySecAgentCheckMode(CThostFtdcSecAgentCheckModeField* pSecAgentCheckMode, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询二级代理商信息响应
void CTPTradeHandler::OnRspQrySecAgentTradeInfo(CThostFtdcSecAgentTradeInfoField* pSecAgentTradeInfo, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询期权交易成本响应
void CTPTradeHandler::OnRspQryOptionInstrTradeCost(CThostFtdcOptionInstrTradeCostField* pOptionInstrTradeCost, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询期权合约手续费响应
void CTPTradeHandler::OnRspQryOptionInstrCommRate(CThostFtdcOptionInstrCommRateField* pOptionInstrCommRate, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询执行宣告响应
void CTPTradeHandler::OnRspQryExecOrder(CThostFtdcExecOrderField* pExecOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询询价响应
void CTPTradeHandler::OnRspQryForQuote(CThostFtdcForQuoteField* pForQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询报价响应
void CTPTradeHandler::OnRspQryQuote(CThostFtdcQuoteField* pQuote, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询期权自对冲响应
void CTPTradeHandler::OnRspQryOptionSelfClose(CThostFtdcOptionSelfCloseField* pOptionSelfClose, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询投资单元响应
void CTPTradeHandler::OnRspQryInvestUnit(CThostFtdcInvestUnitField* pInvestUnit, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询组合合约安全系数响应
void CTPTradeHandler::OnRspQryCombInstrumentGuard(CThostFtdcCombInstrumentGuardField* pCombInstrumentGuard, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询申请组合响应
void CTPTradeHandler::OnRspQryCombAction(CThostFtdcCombActionField* pCombAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询转帐流水响应
void CTPTradeHandler::OnRspQryTransferSerial(CThostFtdcTransferSerialField* pTransferSerial, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询银期签约关系响应
void CTPTradeHandler::OnRspQryAccountregister(CThostFtdcAccountregisterField* pAccountregister, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///错误应答
void CTPTradeHandler::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
    if (pRspInfo)
    {
        spdlog::error("[CTPTradeHandler] OnRspError: ErrorID={}, Msg={}",
            pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    }
}


///报单通知
void CTPTradeHandler::OnRtnOrder(CThostFtdcOrderField* pOrder)
{
}

///成交通知
void CTPTradeHandler::OnRtnTrade(CThostFtdcTradeField* pTrade)
{
}

///报单录入错误回报
void CTPTradeHandler::OnErrRtnOrderInsert(CThostFtdcInputOrderField* pInputOrder, CThostFtdcRspInfoField* pRspInfo)
{
}

///报单操作错误回报
void CTPTradeHandler::OnErrRtnOrderAction(CThostFtdcOrderActionField* pOrderAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///合约交易状态通知
void CTPTradeHandler::OnRtnInstrumentStatus(CThostFtdcInstrumentStatusField* pInstrumentStatus)
{
}

///交易所公告通知
void CTPTradeHandler::OnRtnBulletin(CThostFtdcBulletinField* pBulletin)
{
}

///交易通知
void CTPTradeHandler::OnRtnTradingNotice(CThostFtdcTradingNoticeInfoField* pTradingNoticeInfo)
{
}

///提示条件单校验错误
void CTPTradeHandler::OnRtnErrorConditionalOrder(CThostFtdcErrorConditionalOrderField* pErrorConditionalOrder)
{
}

///执行宣告通知
void CTPTradeHandler::OnRtnExecOrder(CThostFtdcExecOrderField* pExecOrder)
{
}

///执行宣告录入错误回报
void CTPTradeHandler::OnErrRtnExecOrderInsert(CThostFtdcInputExecOrderField* pInputExecOrder, CThostFtdcRspInfoField* pRspInfo)
{
}

///执行宣告操作错误回报
void CTPTradeHandler::OnErrRtnExecOrderAction(CThostFtdcExecOrderActionField* pExecOrderAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///询价录入错误回报
void CTPTradeHandler::OnErrRtnForQuoteInsert(CThostFtdcInputForQuoteField* pInputForQuote, CThostFtdcRspInfoField* pRspInfo)
{
}

///报价通知
void CTPTradeHandler::OnRtnQuote(CThostFtdcQuoteField* pQuote)
{
}

///报价录入错误回报
void CTPTradeHandler::OnErrRtnQuoteInsert(CThostFtdcInputQuoteField* pInputQuote, CThostFtdcRspInfoField* pRspInfo)
{
}

///报价操作错误回报
void CTPTradeHandler::OnErrRtnQuoteAction(CThostFtdcQuoteActionField* pQuoteAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///询价通知
void CTPTradeHandler::OnRtnForQuoteRsp(CThostFtdcForQuoteRspField* pForQuoteRsp)
{
}

///保证金监控中心用户令牌
void CTPTradeHandler::OnRtnCFMMCTradingAccountToken(CThostFtdcCFMMCTradingAccountTokenField* pCFMMCTradingAccountToken)
{
}

///批量报单操作错误回报
void CTPTradeHandler::OnErrRtnBatchOrderAction(CThostFtdcBatchOrderActionField* pBatchOrderAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///期权自对冲通知
void CTPTradeHandler::OnRtnOptionSelfClose(CThostFtdcOptionSelfCloseField* pOptionSelfClose)
{
}

///期权自对冲录入错误回报
void CTPTradeHandler::OnErrRtnOptionSelfCloseInsert(CThostFtdcInputOptionSelfCloseField* pInputOptionSelfClose, CThostFtdcRspInfoField* pRspInfo)
{
}

///期权自对冲操作错误回报
void CTPTradeHandler::OnErrRtnOptionSelfCloseAction(CThostFtdcOptionSelfCloseActionField* pOptionSelfCloseAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///申请组合通知
void CTPTradeHandler::OnRtnCombAction(CThostFtdcCombActionField* pCombAction)
{
}

///申请组合录入错误回报
void CTPTradeHandler::OnErrRtnCombActionInsert(CThostFtdcInputCombActionField* pInputCombAction, CThostFtdcRspInfoField* pRspInfo)
{
}

///请求查询签约银行响应
void CTPTradeHandler::OnRspQryContractBank(CThostFtdcContractBankField* pContractBank, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询预埋单响应
void CTPTradeHandler::OnRspQryParkedOrder(CThostFtdcParkedOrderField* pParkedOrder, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询预埋撤单响应
void CTPTradeHandler::OnRspQryParkedOrderAction(CThostFtdcParkedOrderActionField* pParkedOrderAction, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询交易通知响应
void CTPTradeHandler::OnRspQryTradingNotice(CThostFtdcTradingNoticeField* pTradingNotice, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询经纪公司交易参数响应
void CTPTradeHandler::OnRspQryBrokerTradingParams(CThostFtdcBrokerTradingParamsField* pBrokerTradingParams, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询经纪公司交易算法响应
void CTPTradeHandler::OnRspQryBrokerTradingAlgos(CThostFtdcBrokerTradingAlgosField* pBrokerTradingAlgos, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求查询监控中心用户令牌
void CTPTradeHandler::OnRspQueryCFMMCTradingAccountToken(CThostFtdcQueryCFMMCTradingAccountTokenField* pQueryCFMMCTradingAccountToken, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///银行发起银行资金转期货通知
void CTPTradeHandler::OnRtnFromBankToFutureByBank(CThostFtdcRspTransferField* pRspTransfer)
{
}

///银行发起期货资金转银行通知
void CTPTradeHandler::OnRtnFromFutureToBankByBank(CThostFtdcRspTransferField* pRspTransfer)
{
}

///银行发起冲正银行转期货通知
void CTPTradeHandler::OnRtnRepealFromBankToFutureByBank(CThostFtdcRspRepealField* pRspRepeal)
{
}

///银行发起冲正期货转银行通知
void CTPTradeHandler::OnRtnRepealFromFutureToBankByBank(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起银行资金转期货通知
void CTPTradeHandler::OnRtnFromBankToFutureByFuture(CThostFtdcRspTransferField* pRspTransfer)
{
}

///期货发起期货资金转银行通知
void CTPTradeHandler::OnRtnFromFutureToBankByFuture(CThostFtdcRspTransferField* pRspTransfer)
{
}

///系统运行时期货端手工发起冲正银行转期货请求，银行处理完毕后报盘发回的通知
void CTPTradeHandler::OnRtnRepealFromBankToFutureByFutureManual(CThostFtdcRspRepealField* pRspRepeal)
{
}

///系统运行时期货端手工发起冲正期货转银行请求，银行处理完毕后报盘发回的通知
void CTPTradeHandler::OnRtnRepealFromFutureToBankByFutureManual(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起查询银行余额通知
void CTPTradeHandler::OnRtnQueryBankBalanceByFuture(CThostFtdcNotifyQueryAccountField* pNotifyQueryAccount)
{
}

///期货发起银行资金转期货错误回报
void CTPTradeHandler::OnErrRtnBankToFutureByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo)
{
}

///期货发起期货资金转银行错误回报
void CTPTradeHandler::OnErrRtnFutureToBankByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo)
{
}

///系统运行时期货端手工发起冲正银行转期货错误回报
void CTPTradeHandler::OnErrRtnRepealBankToFutureByFutureManual(CThostFtdcReqRepealField* pReqRepeal, CThostFtdcRspInfoField* pRspInfo)
{
}

///系统运行时期货端手工发起冲正期货转银行错误回报
void CTPTradeHandler::OnErrRtnRepealFutureToBankByFutureManual(CThostFtdcReqRepealField* pReqRepeal, CThostFtdcRspInfoField* pRspInfo)
{
}

///期货发起查询银行余额错误回报
void CTPTradeHandler::OnErrRtnQueryBankBalanceByFuture(CThostFtdcReqQueryAccountField* pReqQueryAccount, CThostFtdcRspInfoField* pRspInfo)
{
}

///期货发起冲正银行转期货请求，银行处理完毕后报盘发回的通知
void CTPTradeHandler::OnRtnRepealFromBankToFutureByFuture(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起冲正期货转银行请求，银行处理完毕后报盘发回的通知
void CTPTradeHandler::OnRtnRepealFromFutureToBankByFuture(CThostFtdcRspRepealField* pRspRepeal)
{
}

///期货发起银行资金转期货应答
void CTPTradeHandler::OnRspFromBankToFutureByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期货发起期货资金转银行应答
void CTPTradeHandler::OnRspFromFutureToBankByFuture(CThostFtdcReqTransferField* pReqTransfer, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///期货发起查询银行余额应答
void CTPTradeHandler::OnRspQueryBankAccountMoneyByFuture(CThostFtdcReqQueryAccountField* pReqQueryAccount, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///银行发起银期开户通知
void CTPTradeHandler::OnRtnOpenAccountByBank(CThostFtdcOpenAccountField* pOpenAccount)
{
}

///银行发起银期销户通知
void CTPTradeHandler::OnRtnCancelAccountByBank(CThostFtdcCancelAccountField* pCancelAccount)
{
}

///银行发起变更银行账号通知
void CTPTradeHandler::OnRtnChangeAccountByBank(CThostFtdcChangeAccountField* pChangeAccount)
{
}

///请求查询分类合约响应
void CTPTradeHandler::OnRspQryClassifiedInstrument(CThostFtdcInstrumentField* pInstrument, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///请求组合优惠比例响应
void CTPTradeHandler::OnRspQryCombPromotionParam(CThostFtdcCombPromotionParamField* pCombPromotionParam, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者风险结算持仓查询响应
void CTPTradeHandler::OnRspQryRiskSettleInvstPosition(CThostFtdcRiskSettleInvstPositionField* pRiskSettleInvstPosition, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///风险结算产品查询响应
void CTPTradeHandler::OnRspQryRiskSettleProductStatus(CThostFtdcRiskSettleProductStatusField* pRiskSettleProductStatus, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM期货合约参数查询响应
void CTPTradeHandler::OnRspQrySPBMFutureParameter(CThostFtdcSPBMFutureParameterField* pSPBMFutureParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM期权合约参数查询响应
void CTPTradeHandler::OnRspQrySPBMOptionParameter(CThostFtdcSPBMOptionParameterField* pSPBMOptionParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM品种内对锁仓折扣参数查询响应
void CTPTradeHandler::OnRspQrySPBMIntraParameter(CThostFtdcSPBMIntraParameterField* pSPBMIntraParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM跨品种抵扣参数查询响应
void CTPTradeHandler::OnRspQrySPBMInterParameter(CThostFtdcSPBMInterParameterField* pSPBMInterParameter, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPBM组合保证金套餐查询响应
void CTPTradeHandler::OnRspQrySPBMPortfDefinition(CThostFtdcSPBMPortfDefinitionField* pSPBMPortfDefinition, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者SPBM套餐选择查询响应
void CTPTradeHandler::OnRspQrySPBMInvestorPortfDef(CThostFtdcSPBMInvestorPortfDefField* pSPBMInvestorPortfDef, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者新型组合保证金系数查询响应
void CTPTradeHandler::OnRspQryInvestorPortfMarginRatio(CThostFtdcInvestorPortfMarginRatioField* pInvestorPortfMarginRatio, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者产品SPBM明细查询响应
void CTPTradeHandler::OnRspQryInvestorProdSPBMDetail(CThostFtdcInvestorProdSPBMDetailField* pInvestorProdSPBMDetail, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者商品组SPMM记录查询响应
void CTPTradeHandler::OnRspQryInvestorCommoditySPMMMargin(CThostFtdcInvestorCommoditySPMMMarginField* pInvestorCommoditySPMMMargin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///投资者商品群SPMM记录查询响应
void CTPTradeHandler::OnRspQryInvestorCommodityGroupSPMMMargin(CThostFtdcInvestorCommodityGroupSPMMMarginField* pInvestorCommodityGroupSPMMMargin, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPMM合约参数查询响应
void CTPTradeHandler::OnRspQrySPMMInstParam(CThostFtdcSPMMInstParamField* pSPMMInstParam, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}

///SPMM产品参数查询响应
void CTPTradeHandler::OnRspQrySPMMProductParam(CThostFtdcSPMMProductParamField* pSPMMProductParam, CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast)
{
}


//==================== CTPTraderApi ====================

CTPTraderApi::CTPTraderApi(const std::string& flowPath)
{
    if (!fs::exists(flowPath))
        fs::create_directories(flowPath);

    m_api = CThostFtdcTraderApi::CreateFtdcTraderApi(flowPath.c_str());
    m_handler = std::make_unique<CTPTradeHandler>();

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

    m_api->RegisterSpi(m_handler.get());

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
