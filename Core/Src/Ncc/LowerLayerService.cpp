#include "Includes.hpp"

#include "LowerLayerService.hpp"
#include "config.hpp"

namespace tron
{

LowerLayerService::LowerLayerService()
{
    AddConfigs();
}

bool
LowerLayerService::GetRaIsSlottedAlohaAllowed(uint8_t index) const
{
    return m_isSlottedAlohaAllowed[index];
}

uint32_t
LowerLayerService::GetRaServiceCount()
{
    return m_raServiceCount;
}

double
LowerLayerService::GetDefaultControlRandomizationInterval()
{
    return m_defaultControlRandomizationInterval;
}

void
LowerLayerService::AddConfigs()
{
    // Assign value
    Config& configs = Config::GetInstance();
    m_RcCount = std::stoi(configs.GetValue("RcCount"));
    m_rbdcAllowed = (configs.GetValue("RbdcAllowed") == "true");
    m_vbdcAllowed = (configs.GetValue("VbdcAllowed") == "true");
    
    uint16_t maxService = static_cast<uint16_t>(std::stod(configs.GetValue("MaxServiceRate")));
    uint16_t minService = static_cast<uint16_t>(std::stod(configs.GetValue("MinServiceRate")));
    uint16_t maxVol = static_cast<uint16_t>(std::stod(configs.GetValue("MaxVolunmBytes")));
    uint16_t cra = static_cast<uint16_t>(std::stod(configs.GetValue("ConstantRate")));
    maxServiceRate = std::vector<uint16_t>(m_RcCount, maxService); 
    minServiceRate = std::vector<uint16_t>(m_RcCount, minService);
    maxVolunmBytes = std::vector<uint16_t>(m_RcCount, maxVol);
    m_constantServiceRateInKbps = std::vector<uint16_t>(m_RcCount, cra);

    m_dynamicRatePersistence = static_cast<uint8_t>(std::stoi(configs.GetValue("DynamicRatePersistence")));
    m_volumeBacklogPersistence = static_cast<uint8_t>(std::stoi(configs.GetValue("VolumeBacklogPersistence")));

    m_raServiceCount = std::stoi(configs.GetValue("RaServiceCount"));
    bool saAllowed = (configs.GetValue("SlottedAlohaAllowed") == "true");
    m_isSlottedAlohaAllowed = std::vector<bool>(m_raServiceCount,saAllowed);
    m_defaultControlRandomizationInterval = std::stoi(configs.GetValue("DefaultControlRandomizationInterval"));; // ms

    // CRA DAMA, kbps for ctrl msg
    bool crSendingEnable = (configs.GetValue("CR_SENDING_ENABLE") == "true");
    if(!crSendingEnable)
    {
        m_constantServiceRateInKbps[0] = 0;
        minServiceRate[0] = 0;
    }

    // Output the Configs
    // std::cout << "RC count = " << m_RcCount << std::endl;
    // std::cout << "RBDC allowed = " << m_rbdcAllowed << std::endl;
    // std::cout << "VBDC allowed = " << m_vbdcAllowed << std::endl;
    // std::cout << "Maximum service rate = " << maxServiceRate[0] << std::endl;
    // std::cout << "Minimum service rate = " << minServiceRate[0] << std::endl;
    // std::cout << "Maximum volunm bytes = " << maxVolunmBytes[0] << std::endl;
    // std::cout << "Constant rate =" << m_constantServiceRateInKbps[0] << std::endl;
    // std::cout << "Dynamic rate persistence = " << (int)m_dynamicRatePersistence << std::endl;
    // std::cout << "Volume backlog persistence = " << (int)m_volumeBacklogPersistence << std::endl;
}

}
