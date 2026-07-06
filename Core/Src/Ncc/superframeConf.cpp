#include "Includes.hpp"

#include "frameConf.hpp"
#include "superframeConf.hpp"
#include "waveformconf.hpp"
#include "config.hpp"

namespace tron
{

SuperFrameConf::SuperFrameConf()
{
    // Create a superframe configuration by .txt file and insert it to m_frameConfs
    Config& configs = Config::GetInstance();
    
    double td = std::stod(configs.GetValue("Superframe0TargetDuration")); // s
    
    m_frameCount = std::stoi(configs.GetValue("FrameCount"));
    for(uint32_t i = 0; i < m_frameCount; i++)
    {
        std::string prefix = "Frame" + std::to_string(i);
        double bw = std::stod(configs.GetValue(prefix + "Bandwidth"))*std::pow(10,6);
        double carrBw = std::stod(configs.GetValue(prefix + "CarrierBandwidth"))*std::pow(10,6);
        double sprf = std::stod(configs.GetValue(prefix + "SpreadingFactor"));
        double spaf = std::stod(configs.GetValue(prefix + "SpacingFactor"));
        double rolf = std::stod(configs.GetValue(prefix + "RollOffFactor"));
        bool raEnable = (configs.GetValue(prefix + "RaEnable") == "true");
        bool logonEnable = (configs.GetValue(prefix + "LogonEnable") == "true");
        WaveformConf* wfconf = new WaveformConf();
        FrameConf* frmConf = new FrameConf(bw, carrBw, sprf, spaf, rolf, td, wfconf, raEnable);
        m_frameConfs.push_back(frmConf);

        if(raEnable)
        {
            if (logonEnable)
            {
                m_logonChannelIndex = m_raChannels.size();
                m_logonEnabled = true;
            }

            for (uint32_t j = 0; j < frmConf->GetCarrierCount(); j++)
            {
                m_raChannels.push_back(std::make_tuple(i, j, frmConf->GetAllocationChannelId()));
            }
        }

        m_duration = td;
    }
}

FrameConf*
SuperFrameConf::GetFrameConf(uint8_t index) const
{
    return m_frameConfs[index];
}

uint32_t
SuperFrameConf::GetFrameCount() const
{
    return m_frameCount;
}

uint8_t
SuperFrameConf::GetRaChannelAllocationChannelId(uint8_t raChannel) const // get RA channel configuration ID
{
    uint8_t allocationChannel = 0;

    if (raChannel < m_raChannels.size())
    {
        allocationChannel = std::get<2>(m_raChannels[raChannel]);
    }
    else
    {
        std::cout << "Channel out of range!!!\n";
    }

    return allocationChannel;
}

uint8_t
SuperFrameConf::GetRaChannelFrameId(uint8_t raChannel) const
{
    uint8_t frameId = 0;

    if (raChannel < m_raChannels.size())
    {
        frameId = std::get<0>(m_raChannels[raChannel]);
    }
    else
    {
        std::cout << "Channel out of range!!!\n";
    }

    return frameId;
}

uint32_t
SuperFrameConf::GetCarrierId(uint8_t frameId, uint16_t frameCarrierId)
{
    uint32_t carrierId = frameCarrierId;
    for (uint8_t i = 0; i < frameId; i++)
    {                
        carrierId += m_frameConfs[i]->GetCarrierCount();
    }
    return carrierId;
}

double
SuperFrameConf::GetCarrierFrequencyHz (uint32_t carrierId) const
{
    double frameStartFrequency = 0.0;
    uint32_t carrierIdInFrame = carrierId;

    uint8_t frameId = GetCarrierFrame (carrierId);

    for (uint8_t i = 0; i < frameId; ++i)
    {
        carrierIdInFrame -= m_frameConfs[i]->GetCarrierCount ();
        frameStartFrequency += m_frameConfs[i]->GetBandwidth();
    }

    double carrierFrequencyInFrame = m_frameConfs[frameId]->GetCarrierFrequencyHz(carrierIdInFrame);

    return frameStartFrequency + carrierFrequencyInFrame;
}

uint32_t
SuperFrameConf::GetCarrierFrame (uint32_t carrierId) const
{
    uint32_t currentFrame = 0;
    uint32_t lastIdInFrame = m_frameConfs[0]->GetCarrierCount() - 1;

    while (carrierId > lastIdInFrame)
    {
        ++currentFrame;
        lastIdInFrame += m_frameConfs[currentFrame]->GetCarrierCount();
    }

    return currentFrame;
}

double
SuperFrameConf::GetCarrierBandwidthHz (uint32_t carrierId) const
{
  uint8_t frameId = GetCarrierFrame (carrierId);

  return m_frameConfs[frameId]->GetCarrierBandwidthHz();
}

double
SuperFrameConf::GetFrameCapacity(uint32_t frameId, uint32_t wfId)
{
  return m_frameConfs[frameId]->GetCapacityPerFrame(wfId);
}

double
SuperFrameConf::GetCarrierCapacity(uint32_t frameId, uint32_t wfId)
{
  return m_frameConfs[frameId]->GetCapacityPerCarrier(wfId);
}

}
