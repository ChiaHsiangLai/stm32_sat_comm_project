#pragma once
#include "Includes.hpp"

#include "enum.hpp"

namespace tron
{
    class WaveformConf;

class TimeSlotConf
{
    public:

        typedef enum
        {
            SLOT_TYPE_C,  //!< Control slot
            SLOT_TYPE_TR, //!< Traffic slot
            SLOT_TYPE_TRC //!< Control or traffic slot

        } SatTimeSlotType_t;

        // Return the string name of a slot-type enum value for logging.
        static std::string GetSlotTypeName(SatTimeSlotType_t type)
        {
            std::string type_name;
            switch (type)
            {
            case SLOT_TYPE_C:
                type_name = "SLOT_TYPE_C";
                break;
            case SLOT_TYPE_TR:
                type_name = "SLOT_TYPE_TR";
                break;
            case SLOT_TYPE_TRC:
                type_name = "SLOT_TYPE_TRC";
                break;
            default:
                break;
            }
            return type_name;
        }

        // Default-construct a TimeSlotConf with uninitialised fields.
        TimeSlotConf(){};

        // Construct a time-slot descriptor with all scheduling-relevant fields set.
        TimeSlotConf(double startTime, uint32_t waveFormId, uint16_t carrierId, SatTimeSlotType_t slotType):
        m_startTime(startTime),
        m_waveFormId(waveFormId),
        m_frameCarrierId(carrierId),
        m_slotType(slotType)
        {
        }

        // Return the slot start time in seconds relative to the frame epoch.
        inline double GetStartTime() const
        {
            return m_startTime;
        }

        // Return the waveform identifier that determines modulation and coding for this slot.
        inline uint32_t GetWaveFormId() const
        {
            return m_waveFormId;
        }

        // Return the carrier index within the frame that this slot occupies.
        inline uint16_t GetCarrierId() const
        {
            return m_frameCarrierId;
        }

        // Assign the return-channel index so the UT knows which RC this slot serves.
        inline void SetRcIndex(uint8_t rcIndex)
        {
            m_rcIndex = rcIndex;
        }

        // Return the return-channel index associated with this slot.
        inline uint8_t GetRcIndex()
        {
            return m_rcIndex;
        }

        // Return the slot type (control, traffic, or combined).
        inline SatTimeSlotType_t GetSlotType() const
        {
            return m_slotType;
        }

        // Override the slot type, e.g. when a TRC slot is reclassified after allocation.
        inline void SetSlotType(SatTimeSlotType_t slotType)
        {
            m_slotType = slotType;
        }

    private:

        double m_startTime;             // offset from frame start at which the burst begins (seconds)
        uint32_t m_waveFormId;          // waveform used for this burst, determines spectral efficiency
        uint16_t m_frameCarrierId;      // carrier index within the frame
        uint8_t m_rcIndex;              // return-channel index this slot is assigned to
        SatTimeSlotType_t m_slotType;   // classification of the slot as control, traffic, or either
};

class FrameConf
{
    public:

        // Default-construct a FrameConf with zero-initialised parameters.
        FrameConf();

        // Construct a fully specified frame configuration from bandwidth, spreading, roll-off and waveform parameters.
        FrameConf(double bw, double carrBw, double sprf, double spaf, double rolf, double td, WaveformConf* wfconf, bool raEnable);

        typedef std::vector<TimeSlotConf*> SatTimeSlotConfContainer_t;

        // Return the number of carriers derived from total bandwidth and per-carrier bandwidth.
        uint16_t GetCarrierCount() const;

        // Return the waveform configuration shared by all carriers in this frame.
        WaveformConf* GetWaveformConf() const;

        // Return the minimum payload in bytes that can fit in one burst on any carrier.
        uint32_t GetCarrierMinPayloadInBytes() const;

        // bool IsSubdivided();

        // Return the usable bandwidth of one carrier in Hz after guard-band subtraction.
        double GetCarrierBandwidthHz() const;

        // Return the total allocated bandwidth of the frame in Hz.
        double GetBandwidth() const
        {
            return m_bandwidthHz;
        }

        // Return the maximum number of symbols that can be transmitted on one carrier per frame.
        uint32_t GetCarrierMaxSymbols() const;

        // Return the nominal frame duration in seconds.
        double GetDuration()
        {
            return m_duration;
        }

        // Return the spreading factor applied to symbol-rate calculation for this frame.
        double GetSprf()
        {
            return m_spreadingFactor;
        }

        // Return the symbol rate in bauds, accounting for bandwidth, spreading and roll-off.
        double GetSymbolRateInBauds();

        // Return the allocation-channel ID that links this frame to a RA or DAMA channel.
        inline uint8_t GetAllocationChannelId() const
        {
            return m_allocationChannel;
        }

        // Append a time-slot configuration and return the new total slot count.
        uint16_t AddTimeSlotConf(TimeSlotConf* conf);

        // Return the number of guard-time symbols between consecutive bursts.
        inline uint8_t GetGuardTimeSymbols() const
        {
            return m_guardTimeSymbols;
        }

        // Return the total number of time-slot configurations registered for this frame.
        uint16_t GetTimeSlotCount() const;

        // Look up a time-slot configuration by its slot index.
        TimeSlotConf* GetTimeSlotConf(uint32_t slotId);

        // Return the centre frequency in Hz of the specified carrier within this frame.
        double GetCarrierFrequencyHz (uint16_t carrierId) const;

        // Return true if this frame is designated as a random-access channel.
        bool IsRandomAccess();

        // Return the target frame duration used during configuration (may differ from actual duration).
        inline double GetTargetDuration()
        {
            return m_targetDuration;
        }

        // Return the maximum bit capacity of the entire frame for a given waveform ID.
        double GetCapacityPerFrame(uint32_t wfId);

        // Return the maximum bit capacity of a single carrier for a given waveform ID.
        double GetCapacityPerCarrier(uint32_t wfId);

    private:

        double m_bandwidthHz;                   // total RF bandwidth allocated to this frame in Hz

        uint16_t m_carrierCount;                // number of carriers derived from total / per-carrier bandwidth

        WaveformConf* m_waveformConf;           // waveform table governing modcod selection for all carriers

        uint32_t m_minPayloadPerCarrierInBytes;  // smallest burst payload in bytes, limits minimum allocation granularity

        uint32_t m_maxSymbolsPerCarrier;        // symbol capacity ceiling per carrier per frame

        double m_allocatedBandwidthInHz;        // bandwidth actually assigned to data carriers (excludes guard bands)

        double m_spreadingFactor;               // spreading factor applied before symbol-rate derivation

        double m_spacingFactor;                 // frequency-spacing factor between adjacent carriers

        double m_rollOffFactor;                 // excess bandwidth roll-off factor for pulse shaping

        double m_targetDuration;                // desired frame duration supplied at construction time

        double m_duration;                      // actual frame duration after rounding to integer symbols

        uint8_t m_allocationChannel;            // allocation-channel ID linking this frame to a DAMA or RA channel

        uint8_t m_guardTimeSymbols;             // number of guard symbols between bursts to prevent ISI

        uint16_t m_maxTimeSlotCount = 2047 + 1; // upper bound on time-slot descriptors (ETSI DVB-RCS2 limit)

        bool m_checkSlotLimit;                  // when true, assert that slot count does not exceed m_maxTimeSlotCount

        bool m_isRandomAccess;                  // true when this frame serves a random-access channel

        typedef std::map<uint16_t, SatTimeSlotConfContainer_t> SatTimeSlotConfMap_t; // key = carrier ID
        SatTimeSlotConfMap_t m_timeSlotConfMap; // time-slot descriptors grouped by carrier ID
};

}
