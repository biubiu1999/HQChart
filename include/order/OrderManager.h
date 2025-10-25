#pragma once

#include <zmq.hpp>

#include <string>
#include <functional>
#include <memory>
#include <thread>
#include <atomic>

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

    // 注入执行回报回调：orderId, status
    void setExecutionCallback(std::function<void(int, const std::string&)> cb);

private:
    zmq::context_t ctx_;
    zmq::socket_t pub_;
    zmq::socket_t sub_;
    std::thread th_;
    std::atomic<bool> running_;
    std::function<void(int, const std::string&)> cb_;
    std::atomic<int> nextOrderId_;
};
