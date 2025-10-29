#pragma once
#include <vector>
#include <array>
#include <cmath>
#include <limits>

struct Bar
{
    int64_t ts_open = 0;
    double  open = 0;
    double  high = 0;
    double  low = 0;
    double  close = 0;
    double  vol = 0;
    double  turnover = 0;
    double  open_interest = 0;
    double  iv = 0;
    double  delta = 0;
    double  gamma = 0;
    double  theta = 0;
    double  vega = 0;
    double  rho = 0;
};

class Indicators {
public:
    /*========== 现货 / 期货 ==========*/
    static double MA(const std::vector<double>& v, int n);
    static double EMA(const std::vector<double>& v, int n, double prev_ema = std::nan(""));
    static std::array<double, 3> MACD(const std::vector<double>& c, int fast = 12, int slow = 26, int signal = 9);
    static double RSI(const std::vector<double>& c, int n = 14);
    static std::array<double, 3> KDJ(const class Bar* bars, size_t count, int n = 9);
    static std::array<double, 3> BOLL(const std::vector<double>& c, int n = 20, int k = 2);
    static double ATR(const class Bar* bars, size_t count, int n = 14);
    static double OBV(const std::vector<double>& close, const std::vector<double>& vol);
    static double VWAP(const class Bar* bars, size_t count);
    static std::array<double, 3> ADX(const class Bar* bars, size_t count, int n = 14);

    /*========== 期权 ==========*/
    static double IV(const class Bar* bars, size_t count);              // 加权 IV
    static double Skew(double iv_call, double iv_put);                  // Call-Put Skew
    static double Greeks(const class Bar* bars, size_t count, int greek); // 0=delta 1=gamma ...
};