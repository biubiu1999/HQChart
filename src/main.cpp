#pragma once

#include "CTPMdApi.h"
#include "MarketData.h"
#include "OrderManager.h"
#include "TradeEngine.h"
#include "BacktestEngine.h"
#include "Strategy.h"
#include "RiskManager.h"
#include "Config.h"
#include "DataStore.h"

#include <zmq.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/daily_file_sink.h>   // 每日滚动
#include <spdlog/sinks/rotating_file_sink.h>// 大小滚动
#include <spdlog/sinks/stdout_color_sinks.h>
#include <filesystem>
#include <chrono>
#include <memory>
#include <iostream>

namespace fs = std::filesystem;

/* 生成 logs/YYYYMMDD/ 路径 */
fs::path daily_dir()
{
    auto t = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(t);
    std::tm tm = *std::localtime(&tt);  // 线程安全：复制到本地变量
    std::ostringstream os;
    os << std::put_time(&tm, "%Y%m%d"); // 格式化为20251002
    return fs::path("logs") / os.str();
}

/* 每日更换文件夹 + 10 MB 旋转 */
void init_logger()
{
    // 只计算一次目录路径，避免重复计算
    fs::path log_dir = daily_dir();
    fs::create_directories(log_dir);

    // 日志文件路径：logs/20251002/hundun.log
    std::string base_log = (log_dir / "hundun.log").string();

    /* 旋转参数：10 MB，最多 100 个分片，同目录内续写 */
    auto daily_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
        base_log, 10 * 1024 * 1024, 100, false);

    /* 同时输出到控制台 */
    auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

    // 设置日志格式：仅保留时间(时分秒.毫秒)、级别和内容
    // 格式示例：15:43:22.789 [info]  BidVolume4 [10]
    const std::string log_pattern = "%H:%M:%S.%e [%l]  %v";
    daily_sink->set_pattern(log_pattern);  // 文件日志格式
    console->set_pattern(log_pattern);     // 控制台日志格式

    std::vector<spdlog::sink_ptr> sinks{ console, daily_sink };
    auto logger = std::make_shared<spdlog::logger>("daily", sinks.begin(), sinks.end());

    // 日志配置
    logger->set_level(spdlog::level::debug);
    logger->flush_on(spdlog::level::debug);
    spdlog::set_default_logger(logger);
}

int main()
{
    init_logger();
    spdlog::info("----------混沌交易系统开始启动----------");

    auto store = create_questdb_store("localhost", "postgresql://admin:quest@127.0.0.1:8812/qdb");

    // 实例化各模块
    std::shared_ptr<Config> cfg = std::make_shared<Config>();
    std::shared_ptr<OrderManager> orderManager = std::make_shared<OrderManager>();
    std::shared_ptr<RiskManager> riskManager = std::make_shared<RiskManager>();
    std::shared_ptr<Strategy> strategy = std::make_shared<Strategy>();
    std::shared_ptr<MarketData> marketData = std::make_shared<MarketData>(std::move(store));

    // 互相注入 / 绑定回调
    strategy->setOrderManager(orderManager);
    strategy->setRiskManager(riskManager);

    // 当 OrderManager 收到执行回报时，通知 strategy
    orderManager->setExecutionCallback([strategy](int orderId, const std::string& status) {
            if (status == "FILLED") {
                strategy->onOrderFilled(orderId);
            }
            else {
                spdlog::info("Order {} status {}", orderId, status);
            }
        });

    marketData->setStrategy(strategy);
    marketData->setOrderManager(orderManager);
    marketData->setRiskManager(riskManager);

    // 启动模块
    marketData->start();

    std::unique_ptr<TradeEngine> engine = std::make_unique<TradeEngine>();
    engine->setConfig(cfg);
    engine->start();

    std::unique_ptr<BacktestEngine> backtest = std::make_unique<BacktestEngine>();

    backtest->runBacktest(*strategy);

    // 保持主循环等待 MdFrontConnected/MdLoginSuccess（已有逻辑）
    zmq::context_t context(1);

    zmq::socket_t sub_md(context, zmq::socket_type::sub);
    sub_md.connect("tcp://127.0.0.1:5555");
    sub_md.set(zmq::sockopt::subscribe, "");

    zmq::socket_t sub_td(context, zmq::socket_type::sub);
    sub_td.connect("tcp://127.0.0.1:5556");
    sub_td.set(zmq::sockopt::subscribe, "");

    std::vector<zmq::pollitem_t> items = {
        { sub_md, 0, ZMQ_POLLIN, 0 },
        { sub_td, 0, ZMQ_POLLIN, 0 }
    };

    while (true)
    {

        zmq::poll(items, std::chrono::milliseconds(100));

        if (items[0].revents & ZMQ_POLLIN)
        {
            zmq::message_t msg;
            auto result = sub_md.recv(msg, zmq::recv_flags::none);
            spdlog::info("[md msg] {}", std::string(static_cast<char*>(msg.data()), msg.size()));

            if (result != 0)
            {
                std::string received(static_cast<char*>(msg.data()), msg.size());
                if (!received.empty())
                {
                    engine->HandleMsg(received);
                }
            }
        }

        if (items[1].revents & ZMQ_POLLIN)
        {
            zmq::message_t msg;
            auto result = sub_td.recv(msg, zmq::recv_flags::none);
            spdlog::info("[td msg] {}", std::string(static_cast<char*>(msg.data()), msg.size()));

            if (result != 0)
            {
                std::string received(static_cast<char*>(msg.data()), msg.size());
                if (!received.empty())
                {
                    engine->HandleMsg(received);
                }
            }
        }

        
    }

    spdlog::info("----------混沌交易系统结束运行----------");
    return 0;
}
