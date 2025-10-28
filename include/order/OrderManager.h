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

class OrderManager
{
public:
    OrderManager();
    virtual ~OrderManager();
    virtual void sendOrder(const Order& order);
    virtual void cancelOrder(int orderId);

    // 注入执行回报回调：orderId, status
    void setExecutionCallback(std::function<void(int, const std::string&)> cb);

private:
    zmq::context_t m_ctx;
    zmq::socket_t m_sock_push;
    zmq::socket_t m_sock_pull;
    std::thread m_thread;
    std::atomic<bool> m_running;
    std::function<void(int, const std::string&)> m_callback;
    std::atomic<int> m_nextOrderId;
};
