// Indicators.h
#pragma once
#include <vector>
#include <array>
#include <cmath>
#include <limits>
#include <ta_libc.h>   // <-- 新增

struct Bar {
    int64_t ts_open = 0;
    double  open = 0, high = 0, low = 0, close = 0, vol = 0, turnover = 0, open_interest = 0;
    double  iv = 0, delta = 0, gamma = 0, theta = 0, vega = 0, rho = 0;
};

class Indicators {
public:
    /*========== 现货 / 期货 ==========*/
    static double MA(const std::vector<double>& v, int n);
    static double EMA(const std::vector<double>& v, int n, double prev_ema = std::nan(""));
    static std::array<double, 3> MACD(const std::vector<double>& c, int fast = 12, int slow = 26, int signal = 9);
    static double RSI(const std::vector<double>& c, int n = 14);
    static std::array<double, 3> KDJ(const Bar* bars, size_t count, int n = 9);
    static std::array<double, 3> BOLL(const std::vector<double>& c, int n = 20, int k = 2);
    static double ATR(const Bar* bars, size_t count, int n = 14);
    static double OBV(const std::vector<double>& close, const std::vector<double>& vol);
    static double VWAP(const Bar* bars, size_t count);
    static std::array<double, 3> ADX(const Bar* bars, size_t count, int n = 14);

    /*========== 期权 ==========*/
    static double IV(const Bar* bars, size_t count);
    static double Skew(double iv_call, double iv_put);
    static double Greeks(const Bar* bars, size_t count, int greek); // 0=delta 1=gamma ...
};