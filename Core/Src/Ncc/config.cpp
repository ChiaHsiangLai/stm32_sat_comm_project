#include "Includes.hpp"
#include "config.hpp"

// Embedded build: there is no filesystem, so LoadFromFile()/OutputConfigFile() (which
// used std::ifstream/ofstream/filesystem in the original) are stubbed out. Config
// values are populated instead via SetValue() calls from LoadStaticConfig() (see
// staticConfig.cpp), transcribed once from data/Net_Configurations.txt. GetValue()/
// SetValue() and every call site that uses them (frameConf, superframeConf,
// waveformconf, Dama, ...) are unchanged.

namespace tron
{

bool
Config::LoadFromFile(const std::string& /*path*/)
{
    return false;
}

void
Config::SetValue(const std::string& key, const std::string& value)
{
    m_configs[key] = value;
}

std::string
Config::GetValue(const std::string& key)
{
    auto it = m_configs.find(key);
    if (it != m_configs.end())
        return it->second;
    return "";
}

void
Config::OutputConfigFile(const std::string& /*folder*/, const std::string& /*filename*/)
{
}

}
