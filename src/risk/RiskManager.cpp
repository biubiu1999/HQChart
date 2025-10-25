#include "RiskManager.h"

#include <spdlog/spdlog.h>

RiskManager::RiskManager()
{
}

RiskManager::~RiskManager()
{
}

bool RiskManager::checkOrder(double price, int volume)
{
    // 基础风控：正数价格/数量，单笔数量上限示例 1000
    if (price <= 0.0) {
        spdlog::warn("RiskManager: reject order price <= 0");
        return false;
    }
    if (volume <= 0) {
        spdlog::warn("RiskManager: reject order volume <= 0");
        return false;
    }
    const int MAX_PER_ORDER = 1000;
    if (volume > MAX_PER_ORDER) {
        spdlog::warn("RiskManager: reject order volume > {}", MAX_PER_ORDER);
        return false;
    }
    return true;
}
