#pragma once
#include <string>

struct Order {
    std::string instrument;
    double price;
    int volume;
    char direction; // 'B'买, 'S'卖
};

class OrderManager {
public:
    OrderManager();
    virtual ~OrderManager();
    virtual void sendOrder(const Order& order);
    virtual void cancelOrder(int orderId);
};