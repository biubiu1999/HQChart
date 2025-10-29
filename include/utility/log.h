#pragma once


#include <spdlog/spdlog.h>
#include <spdlog/sinks/daily_file_sink.h>   // 每日滚动
#include <spdlog/sinks/rotating_file_sink.h>// 大小滚动
#include <spdlog/sinks/stdout_color_sinks.h>

#include <filesystem>
#include <chrono>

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
    // 格式示例：15:43:22.789 [info] [main.cpp:42] BidVolume4 [10]
    const std::string log_pattern = "%H:%M:%S.%e [%l] [%s:%#] %v";
    daily_sink->set_pattern(log_pattern);  // 文件日志格式
    console->set_pattern(log_pattern);     // 控制台日志格式

    std::vector<spdlog::sink_ptr> sinks{ console, daily_sink };
    auto logger = std::make_shared<spdlog::logger>("daily", sinks.begin(), sinks.end());

    // 日志配置
    logger->set_level(spdlog::level::trace);
    logger->flush_on(spdlog::level::trace);
    spdlog::set_default_logger(logger);
}
