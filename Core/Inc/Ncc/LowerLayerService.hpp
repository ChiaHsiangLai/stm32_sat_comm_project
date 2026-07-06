#pragma once
#include "Includes.hpp"

namespace tron
{

class LowerLayerService
{
    public:

        // Load default DA and RA service parameters via AddConfigs().
        LowerLayerService();

        // Return the number of return channels (RCs) configured for this UT.
        uint32_t GetRcCount()
        {
            return m_RcCount;
        }

        // Return the Constant Rate Assignment (CRA) in kbps guaranteed for RC rc.
        uint16_t GetCraInKbps(uint8_t rc)
        {
            return m_constantServiceRateInKbps[rc];
        }

        // True when Rate-Based Dynamic Capacity (RBDC) requests are permitted.
        bool GetRbdcAllowed()
        {
            return m_rbdcAllowed;
        }

        // True when Volume-Based Dynamic Capacity (VBDC) requests are permitted.
        bool GetVbdcAllowed()
        {
            return m_vbdcAllowed;
        }

        // Return the maximum allowed service rate in kbps for RC rc (caps RBDC requests).
        uint16_t GetMaxServiceRate(uint8_t rc)
        {
            return maxServiceRate[rc];
        }

        // Return the minimum guaranteed service rate in kbps for RC rc.
        uint16_t GetMinServiceRate(uint8_t rc)
        {
            return minServiceRate[rc];
        }

        // Return the maximum volume backlog in bytes that may be reported for RC rc.
        uint16_t GetMaxVolunmBytes(uint8_t rc)
        {
            return maxVolunmBytes[rc];
        }

        // Return the number of consecutive superframes an RBDC request remains valid.
        uint8_t GetRbdcPersistence()
        {
            return m_dynamicRatePersistence;
        }

        // Return the number of consecutive superframes a VBDC request remains valid.
        uint8_t GetVbdcPersistence()
        {
            return m_volumeBacklogPersistence;
        }

        // True when Slotted Aloha random access is enabled for RA service index.
        bool GetRaIsSlottedAlohaAllowed(uint8_t index) const;

        // Return the total number of Random Access (RA) service entries configured.
        uint32_t GetRaServiceCount();

        // Return the randomisation interval (seconds) applied to periodic control bursts.
        double GetDefaultControlRandomizationInterval();

        // Populate all DA and RA parameters with their default configured values.
        void AddConfigs();

    private:

        // DA config
        uint32_t m_RcCount;                                  // number of return channels assigned to this UT
        bool m_rbdcAllowed;                                  // whether RBDC dynamic requests are enabled
        bool m_vbdcAllowed;                                  // whether VBDC volume backlog requests are enabled
        std::vector<uint16_t> m_constantServiceRateInKbps;   // CRA floor rate per RC (kbps)
        std::vector<uint16_t> maxServiceRate;                 // upper bound on requested rate per RC (kbps)
        std::vector<uint16_t> minServiceRate;                 // lower bound on allocated rate per RC (kbps)
        std::vector<uint16_t> maxVolunmBytes;                 // maximum reportable volume backlog per RC (bytes)
        uint8_t m_volumeBacklogPersistence;                  // frames a VBDC request stays valid without renewal
        uint8_t m_dynamicRatePersistence;                    // frames an RBDC request stays valid without renewal

        // RA config
        uint32_t m_raServiceCount;                           // number of Random Access service descriptors
        std::vector<bool> m_isSlottedAlohaAllowed;           // per-RA-service flag enabling Slotted Aloha
        double m_defaultControlRandomizationInterval;        // jitter window applied to periodic control transmissions
};

}
