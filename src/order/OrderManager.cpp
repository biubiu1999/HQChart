#include "OrderManager.h"

#include <spdlog/spdlog.h>
#include <zmq.hpp>
#include <thread>
#include <atomic>
#include <sstream>
#include <chrono>

OrderManager::OrderManager()
    : m_ctx(1)
    , m_sock_push(m_ctx, zmq::socket_type::push)
    , m_sock_pull(m_ctx, zmq::socket_type::pull)
    , m_running(true)
    , m_nextOrderId(0)
{
    try {
        // 发布订单给执行/撮合（可替换为真实交易 API）
        m_sock_push.connect("tcp://127.0.0.1:5560");
        // 订阅执行/撮合回报
        m_sock_pull.bind("tcp://127.0.0.1:5561");

        // 启动监听线程
        m_thread = std::thread([this]() {
            zmq::pollitem_t items[] = {
                { static_cast<void*>(m_sock_pull), 0, ZMQ_POLLIN, 0 }
            };
            while (m_running)
            {
                int rc = zmq::poll(items, 1, std::chrono::milliseconds(200));
                if (rc > 0 && (items[0].revents & ZMQ_POLLIN)) {
                    zmq::message_t msg;
                    try {
                        zmq::recv_result_t res = m_sock_pull.recv(msg, zmq::recv_flags::none);
                        if (res != 0) continue;

                        std::string s(static_cast<char*>(msg.data()), msg.size());
                        // 期望格式: REPORT|<orderId>|<status>
                        std::istringstream is(s);
                        std::string tag;
                        if (std::getline(is, tag, '|') && tag == "REPORT") {
                            std::string id_s, status;
                            if (std::getline(is, id_s, '|') && std::getline(is, status)) {
                                int oid = std::stoi(id_s);
                                SPDLOG_INFO("OrderManager received report orderId={} status={}", oid, status);
                                if (m_callback) m_callback(oid, status);
                            }
                        }
                    }
                    catch (const std::exception& e) {
                        SPDLOG_ERROR("OrderManager recv error: {}", e.what());
                    }
                }
            }
            });

        SPDLOG_INFO("OrderManager initialized (pub:5560, sub->5561)");
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("OrderManager ctor error: {}", e.what());
    }
}

OrderManager::~OrderManager()
{
    m_running = false;
    try {
        m_sock_push.close();
        m_sock_pull.close();
    }
    catch (...) {}
    if (m_thread.joinable()) m_thread.join();
    try { m_ctx.close(); }
    catch (...) {}
}

void OrderManager::sendOrder(const Order& order)
{
    int orderId = ++m_nextOrderId;

    // 消息格式：ORDER|<orderId>|<instrument>|<price>|<volume>|<dir>
    std::ostringstream os;
    os << "ORDER|" << orderId << "|" << order.instrument << "|" << order.price << "|" << order.volume << "|" << order.direction;
    std::string msg = os.str();

    try {
        zmq::message_t zm(msg.data(), msg.size());
        m_sock_push.send(zm, zmq::send_flags::none);
        SPDLOG_INFO("OrderManager::sendOrder published orderId={} instr={} price={} vol={} dir={}",
            orderId, order.instrument, order.price, order.volume, order.direction);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("OrderManager::sendOrder send failed: {}", e.what());
    }
}

void OrderManager::cancelOrder(int orderId)
{
    std::ostringstream os;
    os << "CANCEL|" << orderId;
    std::string msg = os.str();
    try {
        zmq::message_t zm(msg.data(), msg.size());
        m_sock_push.send(zm, zmq::send_flags::none);
        SPDLOG_INFO("OrderManager::cancelOrder published cancel orderId={}", orderId);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("OrderManager::cancelOrder send failed: {}", e.what());
    }
}

void OrderManager::setExecutionCallback(std::function<void(int, const std::string&)> cb)
{
    m_callback = std::move(cb);
}
