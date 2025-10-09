#pragma once
#include <string>
#include <functional>

class MarketData {
public:
    using TickCallback = std::function<void(const std::string& instrument, double price)>;

    virtual ~MarketData() = default;
    virtual void subscribe(const std::string& instrument) = 0;
    virtual void setTickCallback(TickCallback cb) = 0;
};