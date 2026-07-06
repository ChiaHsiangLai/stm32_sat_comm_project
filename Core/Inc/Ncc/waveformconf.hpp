#pragma once
#include "Includes.hpp"

#include "enum.hpp"

namespace tron
{

class Waveform;

class WaveformConf
{
    public:

        // Default-construct a WaveformConf; waveform entries are populated externally.
        WaveformConf();

        typedef std::vector<uint32_t> BurstLengthContainer_t;

        // Look up a Waveform descriptor by its numeric ID; returns nullptr if not found.
        Waveform* GetWaveform(uint32_t wfID) const;

        // Return the default burst length in symbols used when ACM is disabled.
        uint32_t GetDefaultBurstLength() const;

        // Return the waveform ID selected when ACM is disabled or no C/N0 is available.
        uint32_t GetDefaultWaveformId() const;

        // Select the most spectrally efficient waveform whose C/N0 threshold does not exceed cno; returns false if none qualify.
        bool GetBestWaveformId(double cno,double symbolRateInBaud,uint32_t& wfId,double& cnoThreshold,uint32_t burstLength) const;

        // Return true when Adaptive Coding and Modulation is active, enabling per-burst waveform selection.
        inline bool IsAcmEnabled() const
        {
            return m_acmEnabled;
        }

        static const uint32_t SHORT_BURST_LENGTH = 536;  // short burst length in symbols (DVB-RCS2 standard value)

        static const uint32_t LONG_BURST_LENGTH = 1616;  // long burst length in symbols (DVB-RCS2 standard value)

        // Return the list of burst lengths supported by this waveform set.
        inline const BurstLengthContainer_t& GetSupportedBurstLengths() const
        {
            return m_supportedBurstLengthsInSymbols;
        }

        // Find the waveform ID with the lowest C/N0 threshold for the given burst length; used as fallback.
        bool GetMostRobustWaveformId(uint32_t& wfId, uint32_t burstLength) const;

        // Return the number of waveforms registered in this configuration.
        uint32_t GetWfCount() const
        {
            return m_waveforms.size();
        }

    private:

        std::map<uint32_t, Waveform*> m_waveforms;              // waveform table keyed by waveform ID
        uint32_t m_defaultWfId;                                  // waveform ID used when ACM is disabled
        bool m_acmEnabled;                                       // true when ACM selects waveform per burst based on C/N0
        double m_targetBLER;                                     // target block error rate used to set Eb/N0 thresholds
        WaveFormBurstLength m_burstLength;                       // enum selecting short or long burst-length mode
        BurstLengthContainer_t m_supportedBurstLengthsInSymbols; // set of burst lengths available for scheduling

};

}
