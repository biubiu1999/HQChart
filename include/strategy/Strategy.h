#pragma once
#include <string>

class Strategy
{
public:
    Strategy();
    virtual ~Strategy();
    virtual void onTick(const std::string& instrument, double price);
    virtual void onOrderFilled(int orderId);
};