#pragma once
#include "Indicators.h"

#include "MarketDataMessage.h"

#include <chrono>

struct Tick;
struct Bar;

class KlineBuilder {
public:
    explicit KlineBuilder(uint64_t interval_ms);
    ~KlineBuilder() = default;

    // 线程安全：可被任意线程调用
    void on_tick(const FutureTick& t);

    // 当前正在形成的 bar
    [[nodiscard]] const Bar& current() const noexcept { return cur_; }

    // 手动收盘（回测用）
    Bar finish();

private:
    uint64_t interval_ = 0;   // 毫秒
    int64_t  cur_start_ = 0;
    Bar      cur_{};
};