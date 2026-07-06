#include "Includes.hpp"

#include "frameConf.hpp"
#include "waveformconf.hpp"
#include "waveform.hpp"
#include "enum.hpp"

namespace tron
{

FrameConf::FrameConf()
{
}

FrameConf::FrameConf(double bw, double carrBw, double sprf, double spaf, double rolf, double td, WaveformConf* wfconf, bool raEnable):
    m_bandwidthHz(bw),
    m_waveformConf(wfconf),
    m_allocatedBandwidthInHz(carrBw),
    m_spreadingFactor(sprf),
    m_spacingFactor(spaf),
    m_rollOffFactor(rolf),
    m_targetDuration(td),
    m_allocationChannel(0), // default RA configuration ID = 0
    m_guardTimeSymbols(0),
    m_checkSlotLimit(false),
    m_isRandomAccess(raEnable)
{
    m_carrierCount = m_bandwidthHz / m_allocatedBandwidthInHz;
    
    uint32_t defWaveFormId = m_waveformConf->GetDefaultWaveformId();
    Waveform* defWaveform = m_waveformConf->GetWaveform(defWaveFormId);

    // calculate slot details based on given parameters and default waveform
    double symbolrate = GetSymbolRateInBauds();
    double timeSlotDuration = defWaveform->GetBurstDuration(symbolrate);
    uint32_t carrierSlotCount = m_targetDuration/timeSlotDuration;
    m_duration = carrierSlotCount*timeSlotDuration;
    m_maxSymbolsPerCarrier = carrierSlotCount*defWaveform->GetBurstLengthInSymbols();

    // default time slots allocation
    uint32_t frameTimeSlotCount = 0;
    for (uint32_t i = 0; i < m_carrierCount; i++) // Created time slots for every carrier and add them to frame configuration
    {
        for (uint32_t j = 0; j < carrierSlotCount; j++)
        {
            double guardTime = (m_guardTimeSymbols/2)/GetSymbolRateInBauds();
            TimeSlotConf* timeSlot = new TimeSlotConf(timeSlotDuration+guardTime,defWaveFormId,i,TimeSlotConf::SatTimeSlotType_t::SLOT_TYPE_TRC);
            timeSlot->SetRcIndex(0); // default RC index = 0
            AddTimeSlotConf(timeSlot);

            frameTimeSlotCount++;

            if (m_checkSlotLimit && (frameTimeSlotCount > m_maxTimeSlotCount))
            {
                std::cout << "Time slot count is over limit. Check frame configuration!!!\n";
            }
        }
        bool stop = true;
    }
}

uint16_t
FrameConf::GetCarrierCount() const
{
    return m_carrierCount;
}

WaveformConf*
FrameConf::GetWaveformConf() const
{
    return m_waveformConf;
}

uint32_t
FrameConf::GetCarrierMinPayloadInBytes() const
{
    return m_minPayloadPerCarrierInBytes;
}

uint32_t
FrameConf::GetCarrierMaxSymbols() const
{
    return m_maxSymbolsPerCarrier;
}

// bool
// FrameConf::IsSubdivided()
// {

// }

double
FrameConf::GetCarrierBandwidthHz() const
{
//     double bandwidth = 0.0;

//     switch (bandwidthType)
//     {
//     case CarrierBandwidthType::ALLOCATED_BANDWIDTH:
//         bandwidth = m_btuConf->GetAllocatedBandwidthInHz();
//         break;

//     case CarrierBandwidthType::OCCUPIED_BANDWIDTH:
//         bandwidth = m_btuConf->GetOccupiedBandwidthInHz();
//         break;

//     case CarrierBandwidthType::EFFECTIVE_BANDWIDTH:
//         bandwidth = m_btuConf->GetEffectiveBandwidthInHz();
//         break;

//     default:
//         NS_FATAL_ERROR("Invalid bandwidth type!!!");
//         break;
//     }
        
    double bandwidth = m_spreadingFactor * m_allocatedBandwidthInHz / ((m_spacingFactor + 1.00) * (m_rollOffFactor + 1.00));

    return bandwidth;
}

double
FrameConf::GetSymbolRateInBauds() // symbols/s
{
    return GetCarrierBandwidthHz()/m_spreadingFactor;
}

uint16_t
FrameConf::AddTimeSlotConf(TimeSlotConf* conf)
{
    // find container for the Carrier from map
    SatTimeSlotConfMap_t::iterator it = m_timeSlotConfMap.find(conf->GetCarrierId()); // <carrier ID, time slot configs>

    // If not found, add new Carrier container to map,
    // otherwise use container found from map
    if (it == m_timeSlotConfMap.end())
    {
        std::pair<SatTimeSlotConfMap_t::iterator, bool> result = m_timeSlotConfMap.insert(std::make_pair(conf->GetCarrierId(), SatTimeSlotConfContainer_t()));

        if (result.second)
        {
            it = result.first;
        }
        else
        {
            it = m_timeSlotConfMap.end();
        }
    }

    // store time slot info to carrier specific container
    it->second.push_back(conf);

    return 0;
}

uint16_t
FrameConf::GetTimeSlotCount() const
{
    uint16_t slotCount = 0;

    if (m_timeSlotConfMap.empty() == false)
    {
        slotCount = m_timeSlotConfMap.size()*m_timeSlotConfMap.begin()->second.size(); // carrier count * time slot confs
    }

    return slotCount;
}

TimeSlotConf*
FrameConf::GetTimeSlotConf(uint32_t slotId)
{
    TimeSlotConf* foundTimeSlot = NULL;

    uint32_t carrierId = slotId / m_timeSlotConfMap.begin()->second.size();
    uint16_t timeSlotIndex = slotId % m_timeSlotConfMap.begin()->second.size();

    SatTimeSlotConfMap_t::const_iterator foundCarrier = m_timeSlotConfMap.find(carrierId);

    if (foundCarrier != m_timeSlotConfMap.end() && timeSlotIndex < foundCarrier->second.size())
    {
        foundTimeSlot = foundCarrier->second[timeSlotIndex];
    }
    else
    {
        std::cout << "slotId: " << slotId << ", Time slots num: " << foundCarrier->second.size() << "\n";
        std::cout << "Index is invalid!!!\n";
    }

    return foundTimeSlot;
}

double
FrameConf::GetCarrierFrequencyHz (uint16_t carrierId) const
{
  double carrierBandwidthHz = GetCarrierBandwidthHz();

  return ((carrierBandwidthHz*carrierId)+(carrierBandwidthHz/2.0));
}

bool
FrameConf::IsRandomAccess()
{
    return m_isRandomAccess;
}

double
FrameConf::GetCapacityPerFrame(uint32_t wfId)
{    
    Waveform* wf = m_waveformConf->GetWaveform(wfId);

    // calculate slot details based on given parameters and given waveform
    double symbolrate = GetSymbolRateInBauds();
    double timeSlotDuration = wf->GetBurstDuration(symbolrate);
    uint32_t carrierSlotCount = m_targetDuration/timeSlotDuration;

    uint32_t total_bytes = 0;
    for (uint32_t i = 0; i < m_carrierCount; i++)
    {
        for (uint32_t j = 0; j < carrierSlotCount; j++)
        {
            total_bytes += wf->GetPayloadInBytes();
        }
    }
    double capacity = (total_bytes* 8.0/1000)/GetDuration(); // kbps
    return capacity;
}

double
FrameConf::GetCapacityPerCarrier(uint32_t wfId)
{    
    Waveform* wf = m_waveformConf->GetWaveform(wfId);

    // calculate slot details based on given parameters and given waveform
    double symbolrate = GetSymbolRateInBauds();
    double timeSlotDuration = wf->GetBurstDuration(symbolrate);
    uint32_t carrierSlotCount = m_targetDuration/timeSlotDuration;

    uint32_t total_bytes = 0;
    for (uint32_t j = 0; j < carrierSlotCount; j++)
    {
        total_bytes += wf->GetPayloadInBytes();
    }
    
    double capacity = (total_bytes* 8.0/1000)/GetDuration(); // kbps
    return capacity;
}

}
