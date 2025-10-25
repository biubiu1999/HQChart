#include "Strategy.h"
#include "OrderManager.h"
#include "RiskManager.h"

#include <spdlog/spdlog.h>
#include <unordered_map>
#include <mutex>

// 简单策略示例：当 instrument 首次出现或价格下跌超过阈值时发买单，示范用
Strategy::Strategy()
{
}

Strategy::~Strategy()
{
}

void Strategy::setOrderManager(std::shared_ptr<OrderManager> om)
{
    orderManager_ = om;
}

void Strategy::setRiskManager(std::shared_ptr<RiskManager> rm)
{
    riskManager_ = rm;
}

void Strategy::onTick(const std::string& instrument, double price)
{
    static std::unordered_map<std::string, double> lastPrice;
    static std::mutex m;

    {
        std::lock_guard<std::mutex> lk(m);
        double prev = 0.0;
        auto it = lastPrice.find(instrument);
        if (it != lastPrice.end()) prev = it->second;

        // 如果是首次或价格下跌超过 0.2%（示例），尝试下单
        bool shouldBuy = false;
        if (prev == 0.0) shouldBuy = true;
        else if (price < prev * 0.998) shouldBuy = true;

        lastPrice[instrument] = price;

        if (shouldBuy && orderManager_ && riskManager_) {
            // 构造订单（示例：市价/限价参见 Order 结构）
            Order o;
            o.instrument = instrument;
            o.price = price; // 限价用当前价
            o.volume = 1; // 示例量
            o.direction = 'B';

            // 风控检查
            if (!riskManager_->checkOrder(o.price, o.volume)) {
                spdlog::warn("Strategy::onTick 风控拒绝订单 {} @ {} x{}", instrument, o.price, o.volume);
                return;
            }

            spdlog::info("Strategy::onTick 下单请求 {} @ {} x{}", instrument, o.price, o.volume);
            orderManager_->sendOrder(o);
        }
    }
}

void Strategy::onOrderFilled(int orderId)
{
    spdlog::info("Strategy::onOrderFilled orderId={}", orderId);
    // 用户策略收到成交回报后的业务处理（更新持仓、日志等）
}
