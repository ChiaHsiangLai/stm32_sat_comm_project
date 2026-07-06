#include "Includes.hpp"

#include "Dama.hpp"
#include "LowerLayerService.hpp"

namespace tron
{

Dama::Dama()
{
    m_lls = new LowerLayerService();
    
    uint32_t rcCount = m_lls->GetRcCount();
    m_dynamicRateRequestedInKbps = std::vector<uint16_t>(rcCount, 0.0); // RBDC DAMA, kbps
    m_volumeBacklogRequestedInBytes = std::vector<uint32_t>(rcCount, 0); // VBDC DAMA, bytes
    m_volumeBacklogPersistence = m_lls->GetVbdcPersistence();
    m_dynamicRatePersistence = m_lls->GetRbdcPersistence();
};

uint32_t
Dama::GetRcCount()
{
    return m_lls->GetRcCount();
}

uint16_t
Dama::GetcraKbps(uint8_t rc)
{
    return m_lls->GetCraInKbps(rc);
}

void
Dama::UpdateRbdckbps(uint8_t rc, uint16_t val)
{
    uint16_t craKbps = m_lls->GetCraInKbps(rc);
    uint16_t rateBasedKbps = craKbps + val;

    if (m_lls->GetRbdcAllowed() == true)
    {
        if (rateBasedKbps > m_lls->GetMaxServiceRate(rc))
        {
            m_dynamicRateRequestedInKbps[rc] = m_lls->GetMaxServiceRate(rc) - craKbps;
        }
        else if (rateBasedKbps < m_lls->GetMinServiceRate(rc))
        {
            m_dynamicRateRequestedInKbps[rc] = m_lls->GetMinServiceRate(rc) - craKbps;
        }
        else
        {
            m_dynamicRateRequestedInKbps[rc] = val;
        }
    }
};

void
Dama::UpdateVbdcBytes(uint8_t rc, uint16_t val)
{
    if (m_lls->GetVbdcAllowed() == true)
    {
        SetVbdcBytes(rc, m_volumeBacklogRequestedInBytes[rc] + val);
    }
};

void
Dama::SetVbdcBytes(uint8_t rc, uint16_t val)
{
    if (m_lls->GetVbdcAllowed() == true)
    {
        m_volumeBacklogRequestedInBytes[rc] = val;
        if (m_volumeBacklogRequestedInBytes[rc] > m_lls->GetMaxVolunmBytes(rc))
        {
            m_volumeBacklogRequestedInBytes[rc] = m_lls->GetMaxVolunmBytes(rc);
        }
    }
};

uint16_t
Dama::GetMinRbdcKbps(uint8_t rc)
{
    uint16_t minRbdc = 0;
    if (m_lls->GetRbdcAllowed() == true)
    {
        uint16_t cra = m_lls->GetCraInKbps(rc);
        if(m_lls->GetMinServiceRate(rc) > cra)
        {
            minRbdc = m_lls->GetMinServiceRate(rc) - cra;
        }
    }
    return minRbdc;
};

uint16_t
Dama::GetrbdcKbps(uint8_t rc)
{
    return m_dynamicRateRequestedInKbps[rc];
}

uint16_t
Dama::GetvbdcBytes(uint8_t rc)
{
    return m_volumeBacklogRequestedInBytes[rc];
}

void
Dama::DecrementDynamicRatePersistence()
{
    if (m_dynamicRatePersistence > 0)
    {
        m_dynamicRatePersistence--;
    }

    if (m_dynamicRatePersistence == 0)
    {
        std::fill(m_dynamicRateRequestedInKbps.begin(), m_dynamicRateRequestedInKbps.end(), 0.0);
    }
}

void
Dama::ResetDynamicRatePersistence()
{
    m_dynamicRatePersistence = m_lls->GetRbdcPersistence();
}

void
Dama::DecrementVolumeBacklogPersistence()
{
    if (m_volumeBacklogPersistence > 0)
    {
        m_volumeBacklogPersistence--;
    }

    if (m_volumeBacklogPersistence == 0)
    {
        std::fill(m_volumeBacklogRequestedInBytes.begin(), m_volumeBacklogRequestedInBytes.end(), 0);
    }
}

void
Dama::ResetVolumeBacklogPersistence()
{
    m_volumeBacklogPersistence = m_lls->GetVbdcPersistence();
}

DamaState
Dama::GetState() const
{
    DamaState state;
    state.rbdcKbps = m_dynamicRateRequestedInKbps;
    state.vbdcBytes = m_volumeBacklogRequestedInBytes;
    state.volumeBacklogPersistence = m_volumeBacklogPersistence;
    state.dynamicRatePersistence = m_dynamicRatePersistence;
    return state;
}

void
Dama::SetState(const DamaState& state)
{
    if (state.rbdcKbps.size() == m_dynamicRateRequestedInKbps.size())
        m_dynamicRateRequestedInKbps = state.rbdcKbps;

    if (state.vbdcBytes.size() == m_volumeBacklogRequestedInBytes.size())
        m_volumeBacklogRequestedInBytes = state.vbdcBytes;

    m_volumeBacklogPersistence = state.volumeBacklogPersistence;
    m_dynamicRatePersistence = state.dynamicRatePersistence;
}

}
