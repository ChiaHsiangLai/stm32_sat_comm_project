#pragma once
#include "Includes.hpp"

namespace tron
{

class LowerLayerService;

// Snapshot of the dynamic (RBDC/VBDC) request state of a Dama instance, used to
// carry a UT's in-flight demand across a handover so the new beam scheduler
// doesn't start from zero RBDC until the next CR arrives.
struct DamaState
{
    std::vector<uint16_t> rbdcKbps;
    std::vector<uint32_t> vbdcBytes;
    uint8_t volumeBacklogPersistence;
    uint8_t dynamicRatePersistence;
};

class Dama
{
    public:

        // Default-construct a Dama object; RC vectors are populated from the LowerLayerService.
        Dama();

        // Return the number of return channels (RCs) managed by this DAMA instance.
        uint32_t GetRcCount();

        // Update the RBDC rate request for the specified RC with a new value in kbps.
        void UpdateRbdckbps(uint8_t rc, uint16_t val);

        // Accumulate additional VBDC volume into the backlog for the specified RC.
        void UpdateVbdcBytes(uint8_t rc, uint16_t val);

        // Overwrite (rather than accumulate) the VBDC backlog for the specified RC.
        void SetVbdcBytes(uint8_t rc, uint16_t val);

        // Return the minimum RBDC floor rate in kbps that must always be guaranteed for the RC.
        uint16_t GetMinRbdcKbps(uint8_t rc);

        // Return the current RBDC rate request in kbps for the specified RC.
        uint16_t GetrbdcKbps(uint8_t rc);

        // Return the current VBDC volume backlog in bytes for the specified RC.
        uint16_t GetvbdcBytes(uint8_t rc);

        // Return the Constant Rate Assignment in kbps for the specified RC.
        uint16_t GetcraKbps(uint8_t rc);

        // Decrement the dynamic-rate persistence counter; when it reaches zero RBDC requests are suppressed.
        void DecrementDynamicRatePersistence();

        // Reset the dynamic-rate persistence counter to its configured maximum.
        void ResetDynamicRatePersistence();

        // Decrement the volume-backlog persistence counter; when it reaches zero VBDC requests are suppressed.
        void DecrementVolumeBacklogPersistence();

        // Reset the volume-backlog persistence counter to its configured maximum.
        void ResetVolumeBacklogPersistence();

        // Capture the current RBDC/VBDC request state, e.g. to carry it across a handover.
        DamaState GetState() const;

        // Seed this Dama's RBDC/VBDC request state from a previously captured snapshot.
        void SetState(const DamaState& state);

    private:

        LowerLayerService* m_lls;                               // lower-layer service providing CRA and persistence parameters per RC
        std::vector<uint16_t> m_constantServiceRateInKbps;      // CRA guarantee in kbps for each RC
        std::vector<uint16_t> m_dynamicRateRequestedInKbps;     // current RBDC request in kbps for each RC
        std::vector<uint32_t> m_volumeBacklogRequestedInBytes;  // accumulated VBDC backlog in bytes for each RC
        uint8_t m_volumeBacklogPersistence;                     // remaining superframes before VBDC requests are dropped
        uint8_t m_dynamicRatePersistence;                       // remaining superframes before RBDC requests are dropped
};

}
