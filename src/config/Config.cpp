#include "Config.h"

#include <vector>
#include <fstream>

#define SPDLOG_NO_WCHAR_SUPPORT
#include <spdlog/spdlog.h>

using namespace std;


class ConfigPrivate
{
public:
    ConfigPrivate();
    ~ConfigPrivate();

public:
    void LoadConfig();

public:
    // IP 列表
    vector<string> m_IPList;
    // 交易端口
    string m_TradePort;
    // 行情端口
    string m_TrickPort;
    // 
    string m_BrokerID;
    // 用户ID
    string m_UserID;
    // 密码
    string m_Password;
    // 
    string m_InvestorID;
    // 
    string m_UserProductInfo;
    // 接入认证码
    string m_AuthCode;
    // APPID
    string m_AppID;
    // 产品信息
    string m_InstrumentID;
};

ConfigPrivate::ConfigPrivate()
{
    LoadConfig();
}

ConfigPrivate::~ConfigPrivate()
{

}

void ConfigPrivate::LoadConfig()
{
    const char* INIFile = "config/config.ini";
    ifstream inifile(INIFile);
    if (!inifile.is_open())
    {
        spdlog::warn("Could not open {}", INIFile);
        inifile.clear();
        return;
    }

    spdlog::info("Open file {} success.", INIFile);
    string strtmp, strcfgname, strValue;
    while (getline(inifile, strtmp, '\n'))
    {
        if (strtmp.substr(0, 1) == "#") continue;   //过滤注释

        auto pos = strtmp.find('=');
        if (pos == string::npos) continue; // 跳过无效行

        string key = strtmp.substr(0, pos);
        string value = strtmp.substr(pos + 1);

        if (key.find("IP") != string::npos) {
            m_IPList.push_back(value);
            spdlog::info("配置IP: {}", value);
        }
        else if (key == "TradePort") {
            m_TradePort = value;
            spdlog::info("配置TradePort: {}", value);
        }
        else if (key == "TrickPort") {
            m_TrickPort = value;
            spdlog::info("配置TrickPort: {}", value);
        }
        else if (key == "BrokerID") {
            m_BrokerID = value;
            spdlog::info("配置BrokerID: {}", value);
        }
        else if (key == "UserID") {
            m_UserID = value;
            spdlog::info("配置UserID: {}", value);
        }
        else if (key == "Password") {
            m_Password = value;
            spdlog::info("配置Password: {}", value);
        }
        else if (key == "InvestorID") {
            m_InvestorID = value;
            spdlog::info("配置InvestorID: {}", value);
        }
        else if (key == "UserProductInfo") {
            m_UserProductInfo = value;
            spdlog::info("配置UserProductInfo: {}", value);
        }
        else if (key == "AuthCode") {
            m_AuthCode = value;
            spdlog::info("配置AuthCode: {}", value);
        }
        else if (key == "AppID") {
            m_AppID = value;
            spdlog::info("配置AppID: {}", value);
        }
        else if (key == "InstrumentID") {
            m_InstrumentID = value;
            spdlog::info("配置InstrumentID: {}", value);
        }

    }
}

Config::Config()
    :d(new ConfigPrivate())
{

}

Config::~Config()
{
    delete d;
}

// 获取当前活动IP
string Config::GetActivaIP() const
{
    if (!d->m_IPList.empty())
        return d->m_IPList.at(0);

    return "";
}

// 获取IP列表
vector<string> Config::GetIPList() const
{
    return d->m_IPList;
}

// 获取交易端口
string Config::GetTradePort() const
{
    return d->m_TradePort;
}

// 获取行情端口
string Config::GetTrickPort() const
{
    return d->m_TrickPort;
}


string Config::GetBrokerID() const
{
    return d->m_BrokerID;
}

string Config::GetUserID() const
{
    return d->m_UserID;
}

string Config::GetPassword() const
{
    return d->m_Password;
}

string Config::GetInvestorID() const
{
    return d->m_InvestorID;
}

string Config::GetUserProductInfo() const
{
    return d->m_UserProductInfo;
}

string Config::GetAuthCode() const
{
    return d->m_AuthCode;
}

string Config::GetAppID() const
{
    return d->m_AppID;
}

string Config::GetInstrumentID() const
{
    return d->m_InstrumentID;
}