// MarketDataMessage.h
#pragma once
#include "ThostFtdcUserApiStruct.h"

#include <zmq.hpp>

#include <array>
#include <string_view>
#include <type_traits>
#include <cstdint>
#include <cstring>
#include <cmath>


struct alignas(64) MdPacket
{
    enum Type : uint8_t { DEPTH = 1 };

    Type     type = DEPTH;
    uint32_t len = sizeof(CThostFtdcDepthMarketDataField);
    CThostFtdcDepthMarketDataField data{};
};

// 零拷贝 buffer
template<typename T>
struct RawHolder
{
    static_assert(std::is_trivially_copyable_v<T>,
        "RawHolder: T must be trivially copyable");
    inline static thread_local std::array<std::byte, sizeof(T)> tl_buf;
};

// PUSH 模式发送端
class ZmqPush
{
    zmq::socket_t& m_push;          // 外部传入，单线程使用
public:
    explicit ZmqPush(zmq::socket_t& s) : m_push(s) {}

    // 1. 结构体版本：调用者指定 topic + 零拷贝 Body
    template<typename T>
    void send(std::string_view topic, const T& obj)
    {
        auto& buf = RawHolder<T>::tl_buf;
        std::memcpy(buf.data(), &obj, sizeof(T));

        zmq::message_t topic_msg(topic.data(), topic.size());
        zmq::message_t body(buf.data(), sizeof(T),
            [](void*, void*) {}, nullptr);

        m_push.send(topic_msg, zmq::send_flags::sndmore);
        m_push.send(body, zmq::send_flags::none);
    }

    // 2. 纯文本版本：固定 topic="text"
    void send(std::string_view text)
    {
        constexpr std::string_view kTopic = "text";

        zmq::message_t topic_msg(kTopic.data(), kTopic.size());
        zmq::message_t text_msg(text.data(), text.size());

        m_push.send(topic_msg, zmq::send_flags::sndmore);
        m_push.send(text_msg, zmq::send_flags::none);
    }
};


struct FutureTick
{
    std::string instrument;

    int64_t     ts_ns;              // 纳秒时间戳
    double      price;              // 最新成交价
    double      pre_settle_price;   // 昨日结算价
    double      pre_close_price;    // 昨日收盘价
    double      pre_oi;             // 昨日持仓
    double      open_price;         // 开盘价
    double      highest_price;      // 最高价
    double      lowest_price;       // 最低价
    int64_t     volume;             // 成交量
    int64_t     turnover;           // 成交额
    double      open_interest;      // 当前持仓量
    double      bid_price1;         // 买一价
    int         bid_volume1;        // 买一量
    double      ask_price1;         // 卖一价
    int         ask_volume1;        // 买一量
    double      bid_price2;         // 买二价
    int         bid_volume2;        // 买二量
    double      ask_price2;         // 卖二价
    int         ask_volume2;        // 买二量
    double      bid_price3;         // 买三价
    int         bid_volume3;        // 买三量
    double      ask_price3;         // 卖三价
    int         ask_volume3;        // 买三量
    double      bid_price4;         // 买四价
    int         bid_volume4;        // 买四量
    double      ask_price4;         // 卖四价
    int         ask_volume4;        // 买四量
    double      bid_price5;         // 买五价
    int         bid_volume5;        // 买五量
    double      ask_price5;         // 卖五价
    int         ask_volume5;        // 买五量
    double      aver_price;         // 均价
};

// 精简后的合约静态信息
struct InstrCoreInfo
{
    std::string instrumentID;           // 合约代码
    std::string exchangeID;             // 交易所
    // 产品类型 '1'-期货 '2'-期权 '3'-组合 '4'-即期 '5'-期转现 '6'-延期
    char   productClass = '\0';
    std::string underlyingID;           // 期权标的（期货为空）
    int    volumeMultiple = 1;          // 1 手 = 多少股/吨/张
    double priceTick = 0.0;             // 最小跳动
    double longMarginRatio = 0.0;       // 公司多头保证金率（已含上浮）
    double shortMarginRatio = 0.0;      // 公司空头保证金率
    double openFeeByMoney = 0.0;        // 开仓手续费（金额比例）
    double closeFeeByMoney = 0.0;       // 平仓手续费
    char   optionType = '\0';           // 'C'/'P'，期货为 0
    double strikePrice = 0.0;           // 期权执行价
    bool   isTrading = false;           // 是否可交易
    int    maxOrderVolume = 0;          // 限价单最大手数
};