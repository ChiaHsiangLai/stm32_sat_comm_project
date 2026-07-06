#include "Includes.hpp"

#include "waveform.hpp"

namespace tron
{

Waveform::Waveform(uint32_t wfId, uint32_t modBits, double codeRate, uint32_t payloadBytes, uint32_t lengthInSymbols)
{
    m_wfID = wfId;
    m_modulatedBits = modBits;
    m_codingRate = codeRate;
    m_payloadBytes = payloadBytes;
    m_lengthInSymbols = lengthInSymbols;
    
}

uint32_t
Waveform::GetWfID()
{
    return m_wfID;
};

uint32_t
Waveform::GetBurstLengthInSymbols()
{
    return m_lengthInSymbols;
};

uint32_t
Waveform::GetPayloadInBytes()
{
    return m_payloadBytes;
};

void
Waveform::SetEbNoRequirement(double ebnoRequirement)
{
    m_ebnoRequirement = ebnoRequirement;
}

double
Waveform::GetCNoThreshold(double symbolRateInBaud)
{
    double cnoRequirement = m_ebnoRequirement * symbolRateInBaud * m_codingRate * m_modulatedBits;

    return cnoRequirement;
}

}
