#ifndef __CONFIG_20250926_H__
#define __CONFIG_20250926_H__

#include <string>
#include <vector>

using namespace std;

class ConfigPrivate;
class Config
{
public:
    Config();
    ~Config();

    // 获取当前活动IP
    string GetActivaIP() const;
    // 获取IP列表
    vector<string> GetIPList() const;
    // 获取交易端口
    string GetTradePort() const;
    // 获取行情端口
    string GetTrickPort() const;
    // 获取BrokerID
    string GetBrokerID() const;
    // 获取UserID
    string GetUserID() const;
    // 获取密码
    string GetPassword() const;
    // 获取InvestorID
    string GetInvestorID() const;
    // 获取UserProductInfo
    string GetUserProductInfo() const;
    // 获取AuthCode
    string GetAuthCode() const;
    // 获取AppID
    string GetAppID() const;
    // 获取InstrumentID
    string GetInstrumentID() const;
private:
    ConfigPrivate* d;
};

#endif // __CONFIG_20250926_H__