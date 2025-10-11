#pragma once

class RiskManager {
public:
    RiskManager();
    virtual ~RiskManager();
    virtual bool checkOrder(double price, int volume);
};