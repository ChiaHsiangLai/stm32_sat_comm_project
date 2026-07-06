#pragma once
#include "Includes.hpp"

namespace tron
{

class Waveform
{
    public:

        // Construct a waveform descriptor with its modulation, coding, payload and symbol-length parameters.
        Waveform(uint32_t wfId, uint32_t modBits, double codeRate, uint32_t payloadBytes, uint32_t lengthInSymbols);

        // Return the waveform identifier used to reference this entry in the waveform table.
        uint32_t GetWfID();
        // Return the burst length in symbols, which determines the time this waveform occupies on a carrier.
        uint32_t GetBurstLengthInSymbols();
        // Return the usable payload in bytes carried by one burst of this waveform.
        uint32_t GetPayloadInBytes();

        // Return the burst duration in seconds given the symbol rate of the carrier.
        double GetBurstDuration(double symbolRateInBaud) const
        {
            return m_lengthInSymbols / symbolRateInBaud;
        }

        // Convert the stored Eb/N0 requirement to a C/N0 threshold in dB·Hz at the given symbol rate.
        double GetCNoThreshold(double symbolRateInBaud);

        // Store the Eb/N0 requirement (dB) used to derive the C/N0 selection threshold.
        void SetEbNoRequirement(double ebnoRequirement);

    private:

        uint32_t m_wfID;            // unique identifier for this waveform within the WaveformConf table
        uint32_t m_lengthInSymbols; // number of symbols per burst, sets the time-slot duration
        uint32_t m_payloadBytes;    // net information bytes carried per burst after FEC overhead
        double m_ebnoRequirement;   // minimum Eb/N0 in dB required for reliable reception
        double  m_codingRate;       // FEC code rate (information bits / coded bits)
        uint32_t  m_modulatedBits;  // number of bits per modulated symbol (e.g. 2 for QPSK, 4 for 16-QAM)

};

}
