// MarketDataMessage.h
#pragma once
#include <cstdint>
#include <cstring>
#include "ThostFtdcUserApiStruct.h"

struct alignas(64) MdPacket
{
    enum Type : uint8_t { DEPTH = 1 };

    Type     type = DEPTH;
    uint32_t len = sizeof(CThostFtdcDepthMarketDataField);
    CThostFtdcDepthMarketDataField data{};
};

