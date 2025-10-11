#pragma once
#include <string>
#include <functional>

class MarketData
{
public:
    MarketData();
    virtual ~MarketData();
    virtual void subscribe(const std::string& instrument);
};