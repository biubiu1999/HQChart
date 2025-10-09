#pragma once
#include <string>

class Strategy {
public:
    virtual ~Strategy() = default;
    virtual void onTick(const std::string& instrument, double price) = 0;
    virtual void onOrderFilled(int orderId) = 0;
};