#include "OrderManager.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>
#include <thread>
#include <atomic>
#include <sstream>
#include <chrono>

OrderManager::OrderManager()
    : ctx_(1)
    , pub_(ctx_, zmq::socket_type::pub)
    , sub_(ctx_, zmq::socket_type::sub)
    , running_(true)
    , nextOrderId_(0)
{
    try {
        // 发布订单给执行/撮合（可替换为真实交易 API）
        pub_.bind("tcp://127.0.0.1:5560");
        // 订阅执行/撮合回报
        sub_.connect("tcp://127.0.0.1:5561");
        sub_.set(zmq::sockopt::subscribe, "");

        // 启动监听线程
        th_ = std::thread([this]() {
            zmq::pollitem_t items[] = {
                { static_cast<void*>(sub_), 0, ZMQ_POLLIN, 0 }
            };
            while (running_) {
                int rc = zmq::poll(items, 1, std::chrono::milliseconds(200));
                if (rc > 0 && (items[0].revents & ZMQ_POLLIN)) {
                    zmq::message_t msg;
                    try {
                        sub_.recv(msg, zmq::recv_flags::none);
                        std::string s(static_cast<char*>(msg.data()), msg.size());
                        // 期望格式: REPORT|<orderId>|<status>
                        std::istringstream is(s);
                        std::string tag;
                        if (std::getline(is, tag, '|') && tag == "REPORT") {
                            std::string id_s, status;
                            if (std::getline(is, id_s, '|') && std::getline(is, status)) {
                                int oid = std::stoi(id_s);
                                spdlog::info("OrderManager received report orderId={} status={}", oid, status);
                                if (cb_) cb_(oid, status);
                            }
                        }
                    }
                    catch (const std::exception& e) {
                        spdlog::error("OrderManager recv error: {}", e.what());
                    }
                }
            }
            });

        spdlog::info("OrderManager initialized (pub:5560, sub->5561)");
    }
    catch (const std::exception& e) {
        spdlog::error("OrderManager ctor error: {}", e.what());
    }
}

OrderManager::~OrderManager()
{
    running_ = false;
    try {
        sub_.close();
        pub_.close();
    }
    catch (...) {}
    if (th_.joinable()) th_.join();
    try { ctx_.close(); }
    catch (...) {}
}

void OrderManager::sendOrder(const Order& order)
{
    int orderId = ++nextOrderId_;

    // 消息格式：ORDER|<orderId>|<instrument>|<price>|<volume>|<dir>
    std::ostringstream os;
    os << "ORDER|" << orderId << "|" << order.instrument << "|" << order.price << "|" << order.volume << "|" << order.direction;
    std::string msg = os.str();

    try {
        zmq::message_t zm(msg.data(), msg.size());
        pub_.send(zm, zmq::send_flags::none);
        spdlog::info("OrderManager::sendOrder published orderId={} instr={} price={} vol={} dir={}",
            orderId, order.instrument, order.price, order.volume, order.direction);
    }
    catch (const std::exception& e) {
        spdlog::error("OrderManager::sendOrder send failed: {}", e.what());
    }
}

void OrderManager::cancelOrder(int orderId)
{
    std::ostringstream os;
    os << "CANCEL|" << orderId;
    std::string msg = os.str();
    try {
        zmq::message_t zm(msg.data(), msg.size());
        pub_.send(zm, zmq::send_flags::none);
        spdlog::info("OrderManager::cancelOrder published cancel orderId={}", orderId);
    }
    catch (const std::exception& e) {
        spdlog::error("OrderManager::cancelOrder send failed: {}", e.what());
    }
}

void OrderManager::setExecutionCallback(std::function<void(int, const std::string&)> cb)
{
    cb_ = std::move(cb);
}
