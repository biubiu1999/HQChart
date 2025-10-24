// message/TickDef.h
#pragma once
#include <cstdint>
#include <string>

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

};