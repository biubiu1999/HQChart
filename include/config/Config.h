#ifndef __CONFIG_20250926_H__
#define __CONFIG_20250926_H__

#include <string>
using namespace std;

class ConfigPrivate;
class Config
{
public:
    Config();
    ~Config();

    // 获取当前活动IP
    string GetActivaIP() const;
    // 获取交易端口
    string GetTradePort() const;
    // 获取行情端口
    string GetTrickPort() const;
    // 获取BrokerID
    std::string GetBrokerID() const;
    // 获取UserID
    std::string GetUserID() const;
    // 获取密码
    std::string GetPassword() const;
    // 获取InvestorID
    std::string GetInvestorID() const;
    // 获取UserProductInfo
    std::string GetUserProductInfo() const;
    // 获取AuthCode
    std::string GetAuthCode() const;
    // 获取AppID
    std::string GetAppID() const;
    // 获取InstrumentID
    std::string GetInstrumentID() const;
private:
    ConfigPrivate* d;
};

#endif // __CONFIG_20250926_H__