// message/CleanTick.h
#pragma once
#include <cstdint>
#include <string>

struct CleanTick
{
    int64_t     ts_ns;          // 纳秒时间戳
    std::string instrument;
    double      price;
    int64_t     volume;
    double      open_interest;
    double      bid1;
    double      ask1;
};