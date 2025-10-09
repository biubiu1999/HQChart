#pragma once

class RiskManager {
public:
    virtual ~RiskManager() = default;
    virtual bool checkOrder(double price, int volume) = 0;
};