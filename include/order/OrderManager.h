#pragma once
#include <string>

struct Order {
    std::string instrument;
    double price;
    int volume;
    char direction; // 'B'Âò, 'S'Âô
};

class OrderManager {
public:
    virtual ~OrderManager() = default;
    virtual void sendOrder(const Order& order) = 0;
    virtual void cancelOrder(int orderId) = 0;
};