// Indicators.cpp
#include "Indicators.h"
#include <numeric>
#include <algorithm>
#include <stdexcept>

/*-------------- 工具：把 Bar 数组抽成 TA-Lib 需要的一维 vector --------------*/
template <typename F>
static std::vector<double> extract(const Bar* bars, size_t count, F&& field) {
    std::vector<double> v(count);
    for (size_t i = 0; i < count; ++i) v[i] = field(bars[i]);
    return v;
}

/*-------------- 基础：MA --------------*/
double Indicators::MA(const std::vector<double>& v, int n) {
    if (v.size() < static_cast<size_t>(n)) return std::nan("");
    std::vector<double> out(v.size());
    int beg = 0, nb = 0;
    TA_MA(0, v.size() - 1, v.data(), n, TA_MAType_SMA, &beg, &nb, out.data());
    return nb > 0 ? out[beg + nb - 1] : std::nan("");
}

/*-------------- EMA --------------*/
double Indicators::EMA(const std::vector<double>& v, int n, double prev_ema) {
    if (v.empty()) return std::nan("");
    std::vector<double> out(v.size());
    int beg = 0, nb = 0;
    TA_EMA(0, v.size() - 1, v.data(), n, &beg, &nb, out.data());
    return nb > 0 ? out[beg + nb - 1] : std::nan("");
}

/*-------------- MACD --------------*/
std::array<double, 3> Indicators::MACD(const std::vector<double>& c, int fast, int slow, int signal) {
    if (c.size() < static_cast<size_t>(slow + signal)) return { std::nan(""), std::nan(""), std::nan("") };
    std::vector<double> dif(c.size()), dea(c.size()), macd(c.size());
    int beg = 0, nb = 0;
    TA_MACD(0, c.size() - 1, c.data(), fast, slow, signal, &beg, &nb, dif.data(), dea.data(), macd.data());
    if (nb == 0) return { std::nan(""), std::nan(""), std::nan("") };
    size_t idx = beg + nb - 1;
    return { dif[idx], dea[idx], macd[idx] };
}

/*-------------- RSI --------------*/
double Indicators::RSI(const std::vector<double>& c, int n) {
    if (c.size() < static_cast<size_t>(n + 1)) return std::nan("");
    std::vector<double> out(c.size());
    int beg = 0, nb = 0;
    TA_RSI(0, c.size() - 1, c.data(), n, &beg, &nb, out.data());
    return nb > 0 ? out[beg + nb - 1] : std::nan("");
}

/*-------------- KDJ --------------*/
std::array<double, 3> Indicators::KDJ(const Bar* bars, size_t count, int n) {
    if (count < static_cast<size_t>(n)) return { std::nan(""), std::nan(""), std::nan("") };

    auto high = extract(bars, count, [](const Bar& b) { return b.high; });
    auto low = extract(bars, count, [](const Bar& b) { return b.low; });
    auto close = extract(bars, count, [](const Bar& b) { return b.close; });

    std::vector<double> k(count), d(count);
    int beg = 0, nb = 0;

    // 正确调用：12 参数
    TA_STOCHF(0, static_cast<int>(count - 1),
        high.data(), low.data(), close.data(),
        n,                       // fastK period
        TA_MAType_SMA,           // method for D
        TA_MAType_DEMA,          // fastD period（常用 3）
        &beg, &nb,
        k.data(), d.data());

    if (nb == 0) return { std::nan(""), std::nan(""), std::nan("") };
    size_t idx = beg + nb - 1;
    double kj = 3 * k[idx] - 2 * d[idx];
    return { k[idx], d[idx], kj };
}

/*-------------- BOLL --------------*/
std::array<double, 3> Indicators::BOLL(const std::vector<double>& c, int n, int k) {
    if (c.size() < static_cast<size_t>(n)) return { std::nan(""), std::nan(""), std::nan("") };
    std::vector<double> middle(c.size()), upper(c.size()), lower(c.size());
    int beg = 0, nb = 0;
    TA_BBANDS(0, c.size() - 1, c.data(), n, k, k, TA_MAType_SMA, &beg, &nb, upper.data(), middle.data(), lower.data());
    if (nb == 0) return { std::nan(""), std::nan(""), std::nan("") };
    size_t idx = beg + nb - 1;
    return { middle[idx], upper[idx], lower[idx] };
}

/*-------------- ATR --------------*/
double Indicators::ATR(const Bar* bars, size_t count, int n) {
    if (count < static_cast<size_t>(n + 1)) return std::nan("");
    auto high = extract(bars, count, [](const Bar& b) { return b.high; });
    auto low = extract(bars, count, [](const Bar& b) { return b.low; });
    auto close = extract(bars, count, [](const Bar& b) { return b.close; });
    std::vector<double> out(count);
    int beg = 0, nb = 0;
    TA_ATR(0, count - 1, high.data(), low.data(), close.data(), n, &beg, &nb, out.data());
    return nb > 0 ? out[beg + nb - 1] : std::nan("");
}

/*-------------- OBV --------------*/
double Indicators::OBV(const std::vector<double>& close, const std::vector<double>& vol) {
    if (close.size() != vol.size() || close.empty()) return std::nan("");
    std::vector<double> out(close.size());
    int beg = 0, nb = 0;
    TA_OBV(0, close.size() - 1, close.data(), vol.data(), &beg, &nb, out.data());
    return nb > 0 ? out[beg + nb - 1] : std::nan("");
}

/*-------------- VWAP --------------*/
double Indicators::VWAP(const Bar* bars, size_t count) {
    double pv = 0, v = 0;
    for (size_t i = 0; i < count; ++i) {
        double tp = (bars[i].high + bars[i].low + bars[i].close) / 3.0;
        pv += tp * bars[i].vol;
        v += bars[i].vol;
    }
    return v ? pv / v : std::nan("");   // TA-Lib 无 VWAP，沿用原实现
}

/*-------------- ADX --------------*/
std::array<double, 3> Indicators::ADX(const Bar* bars, size_t count, int n) {
    if (count < static_cast<size_t>(2 * n + 1)) return { std::nan(""), std::nan(""), std::nan("") };
    auto high = extract(bars, count, [](const Bar& b) { return b.high; });
    auto low = extract(bars, count, [](const Bar& b) { return b.low; });
    auto close = extract(bars, count, [](const Bar& b) { return b.close; });
    std::vector<double> outADX(count), outPDI(count), outMDI(count);
    int beg = 0, nb = 0;
    TA_ADX(0, count - 1, high.data(), low.data(), close.data(), n, &beg, &nb, outADX.data());
    TA_PLUS_DI(0, count - 1, high.data(), low.data(), close.data(), n, &beg, &nb, outPDI.data());
    TA_MINUS_DI(0, count - 1, high.data(), low.data(), close.data(), n, &beg, &nb, outMDI.data());
    if (nb == 0) return { std::nan(""), std::nan(""), std::nan("") };
    size_t idx = beg + nb - 1;
    return { outADX[idx], outPDI[idx], outMDI[idx] };
}

/*-------------- 期权 IV 加权 --------------*/
double Indicators::IV(const Bar* bars, size_t count) {
    return VWAP(bars, count);   // Bar::iv 已加权，复用 VWAP
}

/*-------------- 期权 Skew --------------*/
double Indicators::Skew(double iv_call, double iv_put) {
    return iv_call - iv_put;
}

/*-------------- 期权 Greeks --------------*/
double Indicators::Greeks(const Bar* bars, size_t count, int greek) {
    double sum = 0, vol = 0;
    for (size_t i = 0; i < count; ++i) {
        double v = bars[i].vol;
        double g = 0;
        switch (greek) {
        case 0: g = bars[i].delta; break;
        case 1: g = bars[i].gamma; break;
        case 2: g = bars[i].theta; break;
        case 3: g = bars[i].vega;  break;
        case 4: g = bars[i].rho;   break;
        default: return std::nan("");
        }
        sum += g * v;
        vol += v;
    }
    return vol ? sum / vol : std::nan("");
}