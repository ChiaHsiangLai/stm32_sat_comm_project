#pragma once
#include "Includes.hpp"

#include "waveformconf.hpp"
#include "address.hpp"

namespace tron
{

class Waveform;
class LOG;
class FrameConf;
class TbtpCtrlMsg;
class TimeSlotConf;

class Frame
{
  public:

    // statistic var --------------------------------

        double ut_average_request;          // average symbol request across all UTs in this frame
        double ut_total_request;            // sum of all UT symbol requests in this frame
        double throughput;                  // aggregate throughput achieved by this frame
        double frame_util_ratio;            // fraction of frame capacity actually allocated
        double ut_avg_throughput;           // mean per-UT throughput for logging
        double ut_unsatisfied_ratio;        // fraction of UTs whose requests were not fully met
        double ut_fairness_idx;             // Jain's fairness index over UT allocations
        double ut_starvation_ratio;         // fraction of UTs that received zero allocation
        double ut_unsatisfied_ratio_v2;     // alternative unsatisfied ratio using per-RC granularity
        double ut_starvation_ratio_v2;      // alternative starvation ratio using per-RC granularity
        double ut_fairness_idx_v2;          // alternative fairness index using per-RC granularity
        double utRcTsAlloc_unsatisfied_ratio; // fraction of RC-level time-slot allocations below request
        double ut_avg_tsAlloc_Kbps;         // mean allocated throughput per UT in kbps
        double ut_total_req_bytes;          // total bytes requested by all UTs this scheduling round
        double avg_ut_req_bytes;            // mean bytes requested per UT this scheduling round
        double avg_ut_tsAlloc_bytes;        // mean bytes allocated per UT this scheduling round
        double ut_avg_tsAlloc_symbols;      // mean allocated symbols per UT this scheduling round
        double ut_data_rate_unsatisfied_ratio; // fraction of UTs whose data-rate target was not met
        double ut_data_rate_fairness_index; // Jain's fairness index computed over data-rate allocations

        // Compute and update all per-frame statistic member variables above.
        void Statistic();

    // ----------------------------------------------

    // Construct the frame from its configuration descriptor and assign it a unique ID.
    Frame(FrameConf* frameconf, uint32_t frameID);

    // capacity category level for Frame::Allocate
    typedef enum
    {
        CC_LEVEL_CRA,
        CC_LEVEL_CRA_MIN_RBDC,
        CC_LEVEL_CRA_RBDC,
        CC_LEVEL_CRA_RBDC_VBDC,
    } CcLevel_t;

    // The request item structure of UT request information
    class FrameReqItem
    {
      public:
        uint32_t m_craBytes;        // cra request per RC
        uint32_t m_minRbdcBytes;    // minimum RBDC floor request in bytes for this RC
        uint32_t m_rbdcBytes;       // rate-based DAMA request in bytes for this RC
        uint32_t m_vbdcBytes;       // volume-based DAMA request in bytes for this RC

        FrameReqItem()
            : m_craBytes(0),
              m_minRbdcBytes(0),
              m_rbdcBytes(0),
              m_vbdcBytes(0)
        {
        }
    };

    // The container for request item of UT request information
    typedef std::vector<FrameReqItem> FrameReqItemContainer_t;

    // The request structure of UT request information
    class FrameReq
    {
      public:
        bool m_generateCtrlSlot;            // true when a control slot must be reserved for this UT
        double m_cno;                       // measured C/N0 used to select the waveform for this UT
        Address m_address;                  // network address identifying the requesting UT
        FrameReqItemContainer_t m_reqPerRc; // per-RC capacity request items (one entry per RC)

        FrameReq()
            : m_generateCtrlSlot(false),
              m_cno(NAN)
        {
        }

        // Construct a request with pre-populated per-RC request items.
        FrameReq(FrameReqItemContainer_t req)
            : m_generateCtrlSlot(false),
              m_cno(NAN),
              m_reqPerRc(req)
        {
        }
    };

    typedef std::vector<FrameReq*> FrameReqContainer_t;

    // The request item information of UT request for frame
    class FrameInfoReqItem
    {
      public:

        double m_craSymbols;        // cra request per RC
        double m_minRbdcSymbols;    // minimum RBDC floor in symbols for this RC
        double m_rbdcSymbols;       // RBDC request converted to symbols for this RC
        double m_vbdcSymbols;       // VBDC request converted to symbols for this RC

        FrameInfoReqItem():
            m_craSymbols(0.0),
            m_minRbdcSymbols(0.0),
            m_rbdcSymbols(0.0),
            m_vbdcSymbols(0.0)
        {
        }

        // Return the combined symbol count across all DAMA categories for this RC.
        double GetTotalSymbols()
        {
            return (m_craSymbols + m_rbdcSymbols + m_vbdcSymbols);
        }
    };

    typedef std::vector<FrameInfoReqItem> FrameInfoReqItemContainer_t;

    // The request information of UT request for frame
    class FrameInfo
    {
      public:

        bool m_ctrlSlotPresent;                    // whether a control slot is included in this UT's allocation
        double m_craSymbols;                       // total cra request of UT
        double m_minRbdcSymbols;                   // total minimum-RBDC symbols across all RCs for this UT
        double m_rbdcSymbols;                      // total RBDC symbols across all RCs for this UT
        double m_vbdcSymbols;                      // total VBDC symbols across all RCs for this UT

        FrameInfoReqItemContainer_t m_allocInfoPerRc; // per-RC breakdown of symbol allocations

        // Default-construct a FrameInfo with zero-initialised counters.
        FrameInfo();

        // Construct a FrameInfo pre-sized for the given number of return channels.
        FrameInfo(uint8_t countOfRcs);

        // Build FrameInfo from raw byte requests, converting to symbols using the given waveform.
        FrameInfo(FrameReqItemContainer_t& req, Waveform* trcWaveForm, bool ctrlSlotPresent, double ctrlSlotLength);

        // FrameInfoReqItem UpdateTotalCounts();

        // Return the combined symbol count across all DAMA categories for this UT.
        double GetTotalSymbols()
        {
          return (m_craSymbols + m_rbdcSymbols + m_vbdcSymbols);
        };
    };

    // Distribute available frame symbols among UTs as pre-allocation before fine-grained scheduling.
    void PreAllocateSymbols(double targetLoad, bool fcaEnable);

    // Redistribute unused symbols among UTs that still have unsatisfied demand (free-capacity assignment).
    void ShareSymbols(bool fcaEnabled);

    // Clear all allocation state so the frame can be re-used for the next scheduling round.
    void Reset();

    // Attempt to allocate resources for a single UT request at the specified capacity-category level.
    bool Allocate(CcLevel_t ccLevel, FrameReq* frameReq, uint32_t wfID);

    // Return the fraction of frame capacity consumed at the given capacity-category level.
    double GetCcLoad(CcLevel_t ccLevel);

    // Record the symbol-domain request and C/N0 for a UT so the result can be logged later.
    void UpdateAndStoreAllocReq(Address utAddr, double cno, FrameInfo& reqInSymbols);

    // Return the smallest payload (bytes) any carrier in this frame can carry in one burst.
    uint32_t GetCarrierMinPayloadInBytes() const;

    // Return the most robust (lowest-threshold) waveform supported by this frame's waveform set.
    Waveform* GetMostRobustWaveform() const;

    // Return the number of carriers configured for this frame.
    uint16_t GetCarrierCount() const;

    // Return the bandwidth of a single carrier in Hz; optionally query parent FrameConf.
    double GetCarrierBandwidthHz(bool checkParent = false) const;

    // Expose the waveform configuration so callers can query burst-length and ACM settings.
    WaveformConf* GetWfconf()
    {
      return m_waveformConf;
    }

    // Inject the logger so allocation events can be written to the beam scheduler log.
    void SetLog(LOG* log)
    {
      m_log = log;
    }

    // Return the logger associated with this frame.
    LOG* GetLog()
    {
      return m_log;
    }

    // Return a human-readable name for a capacity-category level (used in log output).
    std::string GetCclevelName(CcLevel_t ccLevel);

    // Promote pending requests at the given CC level to confirmed allocations.
    void AcceptRequests(CcLevel_t ccLevel);

    typedef std::vector<TbtpCtrlMsg*> TbtpMsgContainer_t;

    // The first is vector holding information of the allocated bytes, and second is flag telling if control slot is allocated for the UT/RC.
    typedef std::pair<std::vector<uint32_t>, bool> UtAllocInfoItem_t;
    typedef std::map<Address, UtAllocInfoItem_t, Address::AddressCompare> UtAllocInfoContainer_t; // <ut address, <rc0 val, rc1 val, ...>, bool>

    // Translate symbol-level allocations into TBTP time-slot descriptors and fill the TBTP message list.
    void GenerateTimeSlots(TbtpMsgContainer_t& tbtpContainer, uint32_t maxMsgSizeInBytes, UtAllocInfoContainer_t& utAllocContainer, bool rcBasedAllocationEnabled);

    // Return UTs in the scheduling priority order used by time-slot generation.
    std::vector<Address> SortUts();

    // Return carrier IDs sorted to spread allocations evenly across the frame.
    std::vector<uint16_t> SortCarriers();

    // Return the RC indices for a UT sorted by remaining symbol demand.
    std::vector<uint32_t> SortUtRcs(Address ut);

    // Append a new TBTP message to the container and return a pointer to it.
    TbtpCtrlMsg* CreateNewTbtp(TbtpMsgContainer_t& tbtpContainer);

    // Find or insert the allocation-info record for a UT in the given container.
    UtAllocInfoContainer_t::iterator GetUtAllocItem(UtAllocInfoContainer_t& allocContainer, Address ut);

    // Carve out one time-slot descriptor on the given carrier, consuming symbols from all relevant budgets.
    TimeSlotConf* CreateTimeSlot(uint16_t carrierId, int64_t& utSymbolsToUse, int64_t& carrierSymbolsToUse, int64_t& utSymbolsLeft, int64_t& rcSymbolsLeft, double cno, bool rcBasedAllocationEnabled);

    // Select the best waveform that satisfies the C/N0 constraint and return its ID and threshold.
    bool GetBestWaveform(double cno, uint32_t& waveFormId, double& cnoThreshold) const;

    // Choose the burst length in symbols that maximises efficiency given available and remaining budgets.
    uint32_t GetOptimalBurtsLengthInSymbols(int64_t symbolsToUse, int64_t symbolsLeft, double cno, uint32_t& waveformId);

    // Create a dedicated control time-slot on the given carrier for signalling traffic.
    TimeSlotConf* CreateCtrlTimeSlot(uint16_t carrierId,int64_t& utSymbolsToUse,int64_t& carrierSymbolsToUse,int64_t& utSymbolsLeft,int64_t& rcSymbolsLeft,bool rcBasedAllocationEnabled);

    // Return the numeric identifier that distinguishes this frame within its superframe.
    uint32_t GetFrameId()
    {
      return m_frameId;
    }

    // Override the total symbol budget for this frame (used during initialisation).
    void SetTotalSymbolsInFrame(double symbols)
    {
      m_totalSymbolsInFrame = symbols;
    }

    // Set the maximum number of symbols allowed on a single carrier (caps per-carrier allocation).
    void SetMaxSymbolsPerCarrier(double symbols)
    {
      m_maxSymbolsPerCarrier = symbols;
    }

    // Return the per-carrier symbol capacity used as the allocation ceiling.
    double GetSymbolsPerCarrier()
    {
      return m_maxSymbolsPerCarrier;
    }

    // Return the total RF bandwidth of this frame in Hz (sum of all carrier bandwidths).
    double GetFrameBw();

  private:

    uint16_t m_maxCarrierCount;             // maximum number of carriers this frame can contain

    double m_maxSymbolsPerCarrier;          // symbol capacity ceiling for a single carrier

    double m_totalSymbolsInFrame;           // total symbol budget across all carriers in the frame

    double m_availableSymbolsInFrame;       // symbols still unallocated in the current scheduling round

    double m_preAllocatedCraSymbols;        // cra occupation in frame

    double m_preAllocatedMinRdbcSymbols;    // symbols reserved for minimum-RBDC guarantees

    double m_preAllocatedRdbcSymbols;       // symbols reserved for RBDC requests

    double m_preAllocatedVdbcSymbols;       // symbols reserved for VBDC requests

    bool m_allocationDenied;                // set to true when a request could not be accommodated

    typedef struct
    {
        double m_cno;               // C/N0 estimate for the UT, used for waveform selection
        FrameInfo m_original_req;   // unmodified request received from the UT
        FrameInfo m_request;        // working copy of the request (may be trimmed during scheduling)
        FrameInfo m_allocation;     // final symbol allocation granted to the UT
        uint32_t m_usedwfid;        // waveform ID selected for this UT's burst
    } FrameUTInfo;

    typedef std::map<Address, FrameUTInfo, Address::AddressCompare> UtAllocContainer_t;
    UtAllocContainer_t m_utAllocs;  // per-UT allocation state for the current scheduling round

    typedef std::pair<Address, uint8_t> RcAllocItem_t;
    typedef std::list<RcAllocItem_t> RcAllocContainer_t; // <UT, RC>
    RcAllocContainer_t m_rcAllocs; // ordered list of (UT, RC) pairs that still need symbols

    FrameReqContainer_t m_utReqBytes;       // raw byte-domain requests received from UTs
    UtAllocInfoContainer_t m_utTsAlloc;     // time-slot symbol allocations keyed by UT address
    UtAllocInfoContainer_t m_utTsAllocBytes; // time-slot byte allocations keyed by UT address

    WaveformConf* m_waveformConf;           // waveform table shared by all carriers in this frame

    uint8_t m_guardTimeSymbols;             // inter-burst guard interval in symbols

    Waveform* m_mostRobustWaveform;         // cached reference to the lowest-threshold waveform

    uint32_t m_usedwfid;                    // waveform ID used in the most recent allocation step

    WaveformConf::BurstLengthContainer_t m_burstLenghts; // supported burst lengths copied from WaveformConf

    uint32_t m_frameId;                     // unique index of this frame within the superframe

    FrameConf* m_frameConf;                 // static configuration parameters for this frame

    LOG* m_log;                             // logger for writing frame scheduling events

    class CcReqCompare
    {
      public:
        /**
         * Definition for different comparison types.
         */
        typedef enum
        {
            CC_TYPE_MIN_RBDC, //!< CC_TYPE_MIN_RBDC
            CC_TYPE_RBDC,     //!< CC_TYPE_RBDC
            CC_TYPE_VBDC,     //!< CC_TYPE_VBDC
        } CcReqType_t;

        /**
         * Construct CcReqCompare.
         *
         * \param utAllocContainer Reference to UT allocation container.
         * \param ccReqType Type used for comparisons.
         */
        CcReqCompare(const UtAllocContainer_t& utAllocContainer,
                     CcReqCompare::CcReqType_t ccReqType);

        /**
         * Comparison operator to compare two RC allocations.
         *
         * \param rcAlloc1
         * \param rcAlloc2
         * \return false if first RC allocation is smaller than second.
         */
        bool operator()(RcAllocItem_t rcAlloc1, RcAllocItem_t rcAlloc2);

      private:
        /**
         * Reference to UT allocation container
         */
        const UtAllocContainer_t& m_utAllocContainer;

        /**
         * Type used for comparisons.
         */
        CcReqType_t m_ccReqType;
    };
};

}
