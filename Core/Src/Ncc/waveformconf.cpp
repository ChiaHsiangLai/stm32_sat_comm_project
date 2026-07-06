#include "Includes.hpp"

#include "waveform.hpp"
#include "waveformconf.hpp"
#include "enum.hpp"
#include "config.hpp"
#include "waveformDataStatic.hpp"

namespace tron
{

WaveformConf::WaveformConf():
m_targetBLER(0.01),
m_defaultWfId(17),
m_acmEnabled(false),
m_burstLength(WaveFormBurstLength::SHORT_AND_LONG_BURST)
{

    Config& configs = Config::GetInstance();
    m_defaultWfId = std::stoi(configs.GetValue("DefaultWfId"));
    m_acmEnabled = (configs.GetValue("AcmEnable") == "true");

    // Embedded build: no filesystem, so the waveform table and per-waveform CSI
    // (sinr/BLER) curves are read from the static tables in waveformDataStatic.hpp
    // (transcribed from data/dvbRcs2Waveforms.txt and data/rcs2_waveform_csi_data/*)
    // instead of opening WfConfigFilePath/WfLinkResultDataPath.
    for (const NccWaveformRow& row : kNccWaveformTable)
    {
        Waveform* wf = new Waveform(row.wfId, row.modBits, row.codeRate, row.payloadBytes, row.lengthInSymbols);

        // get ebnoRequirementDb based on target BLER and the lookup table
        double ebnoRequirementDb = 0.0;
        for (const NccCsiTableEntry& csi : kNccCsiTable)
        {
            if (csi.wfId != row.wfId) continue;
            for (uint32_t i = 0; i < csi.count; i++)
            {
                if (m_targetBLER <= csi.samples[i].bler)
                {
                    ebnoRequirementDb = csi.samples[i].sinrDb;
                }
                else
                {
                    break;
                }
            }
            break;
        }
        double ebnoRequirement = std::pow(10.0,ebnoRequirementDb/10.0); // db to linear
        wf->SetEbNoRequirement(ebnoRequirement);

        // store the waveform
        m_waveforms.insert(std::make_pair(row.wfId, wf));
    }

    switch (m_burstLength)
    {
        case WaveFormBurstLength::SHORT_BURST:
            m_supportedBurstLengthsInSymbols.push_back((uint32_t)SHORT_BURST_LENGTH);
            break;
        case WaveFormBurstLength::LONG_BURST:
            m_supportedBurstLengthsInSymbols.push_back((uint32_t)LONG_BURST_LENGTH);
            break;
        case WaveFormBurstLength::SHORT_AND_LONG_BURST:
            m_supportedBurstLengthsInSymbols.push_back((uint32_t)SHORT_BURST_LENGTH);
            m_supportedBurstLengthsInSymbols.push_back((uint32_t)LONG_BURST_LENGTH);
            break;
        default:
            std::cout << "Incorrect choice of burst length." << std::endl;
    }
}

Waveform*
WaveformConf::GetWaveform(uint32_t wfID) const
{
    return m_waveforms.at(wfID);
};

uint32_t
WaveformConf::GetDefaultBurstLength() const
{
    return GetWaveform(m_defaultWfId)->GetBurstLengthInSymbols();
};

uint32_t
WaveformConf::GetDefaultWaveformId() const
{
    return m_defaultWfId;
}

bool
WaveformConf::GetBestWaveformId(double cno, double symbolRateInBaud, uint32_t& wfId, double& cnoThreshold, uint32_t burstLength) const
{
    bool success = false;

    // If ACM is disabled, return the default waveform
    if (!m_acmEnabled || std::isnan(cno))
    {
        wfId = m_defaultWfId;
        success = true;
        return success;
    }

    // Return the waveform with best spectral efficiency
    for (std::map<uint32_t, Waveform*>::const_reverse_iterator rit = m_waveforms.rbegin(); rit != m_waveforms.rend(); ++rit)
    {
        if (rit->second->GetBurstLengthInSymbols() == burstLength)
        {
            double cnoThr = rit->second->GetCNoThreshold(symbolRateInBaud); // get waveform sinr threshold (calculated based on target BLER)
            // The first waveform over the threshold
            if (cnoThr <= cno)
            {
                wfId = rit->first;
                cnoThreshold = cnoThr;
                success = true;
                break;
            }
        }
    }

    return success;
}

bool
WaveformConf::GetMostRobustWaveformId(uint32_t& wfId, uint32_t burstLength) const
{
    bool found = false;

    uint32_t payloadInBytes = std::numeric_limits<uint32_t>::max();

    // find the waveform with the more robust waveform than previous one
    for (std::map<uint32_t,Waveform*>::const_reverse_iterator rit = m_waveforms.rbegin();rit != m_waveforms.rend();++rit)
    {
        if (rit->second->GetBurstLengthInSymbols() == burstLength)
        {
            // The waveform more robust than previous one
            if (rit->second->GetPayloadInBytes() < payloadInBytes)
            {
                payloadInBytes = rit->second->GetPayloadInBytes();
                wfId = rit->first;
                found = true;
            }
        }
    }

    return found;
}

}
