#include "Indicators.h"

#include <numeric>
#include <algorithm>

/*-------------- 基础 --------------*/
double Indicators::MA(const std::vector<double>& v, int n)
{
    if (v.size() < static_cast<size_t>(n)) return std::nan("");
    return std::accumulate(v.end() - n, v.end(), 0.0) / n;
}

double Indicators::EMA(const std::vector<double>& v, int n, double prev_ema)
{
    if (v.empty()) return std::nan("");
    double k = 2.0 / (n + 1);
    double ema = std::isnan(prev_ema) ? v.front() : prev_ema;
    size_t start = std::isnan(prev_ema) ? 1 : v.size() - 1;
    for (size_t i = start; i < v.size(); ++i)
        ema = v[i] * k + ema * (1 - k);
    return ema;
}

std::array<double, 3> Indicators::MACD(const std::vector<double>& c, int fast, int slow, int signal)
{
    double ema12 = EMA(c, fast);
    double ema26 = EMA(c, slow);
    double dif = ema12 - ema26;
    static thread_local double dea = dif;
    dea = EMA(std::vector<double>{dif}, signal, dea);
    double macd = (dif - dea) * 2;
    return { dif, dea, macd };
}

double Indicators::RSI(const std::vector<double>& c, int n)
{
    if (c.size() < static_cast<size_t>(n + 1)) return std::nan("");
    double g = 0, l = 0;
    for (int i = 1; i <= n; ++i) {
        double ch = c[c.size() - n + i] - c[c.size() - n + i - 1];
        if (ch > 0) g += ch; else l -= ch;
    }
    double rs = g / (l + 1e-9);
    return 100.0 - 100.0 / (1 + rs);
}

/*-------------- KDJ --------------*/
std::array<double, 3> Indicators::KDJ(const Bar* bars, size_t count, int n)
{
    if (count < static_cast<size_t>(n)) return { std::nan(""), std::nan(""), std::nan("") };
    double low = std::numeric_limits<double>::max(), high = 0;
    for (size_t i = count - n; i < count; ++i) {
        low = std::min(low, bars[i].low);
        high = std::max(high, bars[i].high);
    }
    double rsv = (bars[count - 1].close - low) / (high - low + 1e-9) * 100;
    static thread_local double k = 50, d = 50;
    k = 2.0 / 3 * k + 1.0 / 3 * rsv;
    d = 2.0 / 3 * d + 1.0 / 3 * k;
    double j = 3 * k - 2 * d;
    return { k, d, j };
}

/*-------------- BOLL --------------*/
std::array<double, 3> Indicators::BOLL(const std::vector<double>& c, int n, int k) {
    double m = MA(c, n);
    if (std::isnan(m)) return { m, m, m };
    double sum = 0;
    for (size_t i = c.size() - n; i < c.size(); ++i)
        sum += (c[i] - m) * (c[i] - m);
    double sigma = std::sqrt(sum / n);
    return { m, m + k * sigma, m - k * sigma };
}

/*-------------- ATR --------------*/
double Indicators::ATR(const Bar* bars, size_t count, int n) {
    if (count < 2) return std::nan("");
    std::vector<double> tr;
    for (size_t i = 1; i < count; ++i) {
        double x1 = bars[i].high - bars[i].low;
        double x2 = std::fabs(bars[i].high - bars[i - 1].close);
        double x3 = std::fabs(bars[i].low - bars[i - 1].close);
        tr.push_back(std::max({ x1, x2, x3 }));
    }
    return EMA(tr, n);
}

/*-------------- OBV --------------*/
double Indicators::OBV(const std::vector<double>& close, const std::vector<double>& vol) {
    if (close.size() != vol.size() || close.empty()) return std::nan("");
    double obv = 0;
    for (size_t i = 1; i < close.size(); ++i) {
        if (close[i] > close[i - 1]) obv += vol[i];
        else if (close[i] < close[i - 1]) obv -= vol[i];
    }
    return obv;
}

/*-------------- VWAP --------------*/
double Indicators::VWAP(const Bar* bars, size_t count) {
    double pv = 0, v = 0;
    for (size_t i = 0; i < count; ++i) {
        double tp = (bars[i].high + bars[i].low + bars[i].close) / 3.0;
        pv += tp * bars[i].vol;
        v += bars[i].vol;
    }
    return v ? pv / v : std::nan("");
}

/*-------------- ADX --------------*/
std::array<double, 3> Indicators::ADX(const Bar* bars, size_t count, int n) {
    if (count < 2 * n + 1) return { std::nan(""), std::nan(""), std::nan("") };
    std::vector<double> dm_p, dm_m, tr;
    for (size_t i = 1; i < count; ++i) {
        double hp = bars[i].high - bars[i - 1].high;
        double lp = bars[i - 1].low - bars[i].low;
        dm_p.push_back(hp > lp ? std::max(hp, 0.0) : 0.0);
        dm_m.push_back(lp > hp ? std::max(lp, 0.0) : 0.0);
        double trv = std::max({ bars[i].high - bars[i].low,
                               std::fabs(bars[i].high - bars[i - 1].close),
                               std::fabs(bars[i].low - bars[i - 1].close) });
        tr.push_back(trv);
    }
    double atr = EMA(tr, n);
    double pdi = 100.0 * EMA(dm_p, n) / atr;
    double mdi = 100.0 * EMA(dm_m, n) / atr;
    double dx = 100.0 * std::fabs(pdi - mdi) / (pdi + mdi + 1e-9);
    static thread_local double adx = dx;
    adx = EMA(std::vector<double>{dx}, n, adx);
    return { adx, pdi, mdi };
}

/*-------------- 期权 IV 加权 --------------*/
double Indicators::IV(const Bar* bars, size_t count)
{
    return VWAP(bars, count);   // Bar 里 iv 已加权，复用 VWAP 逻辑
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