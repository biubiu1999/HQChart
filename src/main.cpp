#pragma once

#include "CTPMdApi.h"
#include "MarketData.h"
#include "OrderManager.h"
#include "TradeEngine.h"
#include "BacktestEngine.h"
#include "Strategy.h"
#include "RiskManager.h"
#include "Config.h"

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
    std::ostringstream os;
    os << std::put_time(std::localtime(&tt), "%Y%m%d"); // 20251002
    return fs::path("logs") / os.str();
}

/* 每日更换文件夹 + 10 MB 旋转 */
void init_logger()
{
    fs::create_directories(daily_dir());                       // 确保目录存在
    std::string base_log = (daily_dir() / "hundun.log").string(); // logs/2023-10-12/app.log

    /* 旋转参数：10 MB，最多 100 个分片，同目录内续写 */
    auto daily_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
        base_log, 10 * 1024 * 1024, 100, false);

    /* 可选：同时控制台 */
    auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

    std::vector<spdlog::sink_ptr> sinks{ console, daily_sink };
    auto logger = std::make_shared<spdlog::logger>("daily", sinks.begin(), sinks.end());
    logger->set_level(spdlog::level::debug);
    logger->flush_on(spdlog::level::debug);
    spdlog::set_default_logger(logger);
}

int main()
{
    init_logger();
    spdlog::info("----------混沌交易系统开始启动----------");

    // 实例化各模块（此处为伪代码，需补充具体实现）
    std::shared_ptr<Config> cfg = std::make_shared<Config>();
    std::shared_ptr<MarketData> marketData = std::make_shared<MarketData>();
    std::shared_ptr<OrderManager> orderManager = std::make_shared<OrderManager>();
    std::shared_ptr<RiskManager> riskManager = std::make_shared<RiskManager>();
    std::unique_ptr<Strategy> strategy = std::make_unique<Strategy>();

    std::unique_ptr<TradeEngine> engine = std::make_unique<TradeEngine>();
    engine->setConfig(cfg);
    engine->start();

    std::unique_ptr<BacktestEngine> backtest = std::make_unique<BacktestEngine>();

    backtest->runBacktest(*strategy);

    while (true)
    {
        // ZeroMQ SUB
        zmq::context_t context(1);
        zmq::socket_t subscriber(context, zmq::socket_type::sub);
        subscriber.connect("tcp://127.0.0.1:5555");
        subscriber.set(zmq::sockopt::subscribe, "");

        // 等待MdFrontConnected消息
        zmq::message_t msg;
        auto result = subscriber.recv(msg, zmq::recv_flags::none);
        if (result == 0)
        {
            continue;
        }

        std::string received(static_cast<char*>(msg.data()), msg.size());
        if (!received.empty())
        {
            engine->HandleMsg(received);
        }
    }

    spdlog::info("----------混沌交易系统结束运行----------");
    return 0;
}