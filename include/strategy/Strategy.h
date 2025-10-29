#pragma once
#include <string>
#include <memory>

struct Order; // forward
class OrderManager;
class RiskManager;

class Strategy
{
public:
    Strategy();
    virtual ~Strategy();

    // tick 回调（由 MarketData 调用）
    virtual void OnTick(const std::string& instrument, double price);

    // 成交/回报通知（由 OrderManager 回调触发）
    virtual void OnOrderFilled(int orderId);

    void SetOrderManager(std::shared_ptr<OrderManager> om);
    void SetRiskManager(std::shared_ptr<RiskManager> rm);

protected:
    std::shared_ptr<OrderManager> m_orderManager;
    std::shared_ptr<RiskManager> m_riskManager;
};
