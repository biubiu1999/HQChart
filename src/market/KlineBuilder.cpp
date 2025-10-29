#include "KlineBuilder.h"

#include <algorithm>

KlineBuilder::KlineBuilder(uint64_t interval_ms) : interval_(interval_ms) {}

void KlineBuilder::OnTick(const FutureTick& t) {
    int64_t aligned = (t.ts_ns / interval_) * interval_;
    if (aligned != cur_start_) [[unlikely]] {
        cur_start_ = aligned;
        cur_.ts_open = aligned;
        cur_.open = cur_.high = cur_.low = cur_.close = t.price;
        cur_.vol = t.volume;
        cur_.turnover = t.turnover;
        cur_.open_interest = 0;
        //cur_.iv = t.iv;
        //cur_.delta = t.delta;
        //cur_.gamma = t.gamma;
        //cur_.theta = t.theta;
        //cur_.vega = t.vega;
        //cur_.rho = t.rho;
    }
    else {
        cur_.high = std::max(cur_.high, t.price);
        cur_.low = std::min(cur_.low, t.price);
        cur_.close = t.price;
        cur_.vol += t.volume;
        cur_.turnover += t.turnover;
        double w = t.volume / (cur_.vol + 1e-9);
        //cur_.iv += w * (t.iv - cur_.iv);
        //cur_.delta += w * (t.delta - cur_.delta);
        //cur_.gamma += w * (t.gamma - cur_.gamma);
        //cur_.theta += w * (t.theta - cur_.theta);
        //cur_.vega += w * (t.vega - cur_.vega);
        //cur_.rho += w * (t.rho - cur_.rho);
    }
}

Bar KlineBuilder::Finish()
{
    Bar b = cur_;
    cur_ = Bar{};
    cur_start_ = 0;
    return b;
}