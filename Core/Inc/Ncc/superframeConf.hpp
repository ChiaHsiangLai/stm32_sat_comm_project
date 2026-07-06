#pragma once
#include "Includes.hpp"

namespace tron
{

class FrameConf;

class SuperFrameConf
{
    public:

        // Default-construct a SuperFrameConf; frames are added externally after construction.
        SuperFrameConf();

        // Return the FrameConf at the given zero-based frame index.
        FrameConf* GetFrameConf(uint8_t index) const;

        // Return the number of frames that make up this superframe.
        uint32_t GetFrameCount() const;

        // Return the total superframe duration in seconds (sum of all frame durations).
        double GetDuration()
        {
            return m_duration;
        }

        // Return the number of random-access channels configured in this superframe.
        uint8_t GetRaChannelCount() const
        {
            return m_raChannels.size();
        }

        // Return the allocation-channel ID for the given RA channel index.
        uint8_t GetRaChannelAllocationChannelId(uint8_t raChannel) const;

        // Return the frame ID that hosts the given RA channel.
        uint8_t GetRaChannelFrameId(uint8_t raChannel) const;

        // Translate a (frameId, per-frame carrierId) pair into a superframe-global carrier ID.
        uint32_t GetCarrierId(uint8_t frameId, uint16_t frameCarrierId);

        // Return the centre frequency in Hz for the given superframe-global carrier ID.
        double GetCarrierFrequencyHz (uint32_t carrierId) const;

        // Return the frame index that contains the given superframe-global carrier ID.
        uint32_t GetCarrierFrame (uint32_t carrierId) const;

        // Return the bandwidth in Hz of the given superframe-global carrier.
        double GetCarrierBandwidthHz (uint32_t carrierId) const;

        // Return the maximum bit capacity of the specified frame for the given waveform ID.
        double GetFrameCapacity(uint32_t frameId, uint32_t wfId);

        // Return the maximum bit capacity of one carrier in the specified frame for the given waveform ID.
        double GetCarrierCapacity(uint32_t frameId, uint32_t wfId);

    private:

        typedef std::vector<FrameConf*> SatFrameConfList_t;

        SatFrameConfList_t m_frameConfs;    // ordered list of frame configurations that form this superframe

        uint32_t m_frameCount;              // cached count of frames, must equal m_frameConfs.size()

        double m_duration;                  // total superframe duration in seconds

        typedef std::tuple<uint8_t, uint8_t, uint8_t> RaChannelInfo_t; // (frameId, carrierId, allocationChannelId)

        std::vector<RaChannelInfo_t> m_raChannels; // per-RA-channel metadata used to locate RA carriers

        uint32_t m_logonChannelIndex;       // index of the designated logon channel within m_raChannels

        bool m_logonEnabled;                // true when a dedicated logon channel is present in the superframe
};

}
