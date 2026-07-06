#pragma once
#include "Includes.hpp"

#include "frame.hpp"
#include "cnoEstimator.hpp"
#include "nccMutex.hpp"
#include "controlMessage.hpp"

namespace tron
{

class Address;
class Packet;
class LOG;
class NccMac;
class Dama;
struct DamaState;
class SuperFrame;
class NccNetDev;

class BeamScheduler
{
    public:

        // Default-construct a BeamScheduler with uninitialised pointers and zero counters.
        BeamScheduler();

        // Inject the logger so all scheduling events are written to the beam-scheduler log file.
        void SetLog(LOG* log);

        // Return the logger associated with this scheduler.
        LOG* GetLog();

        // Store a reference to the NCC MAC layer so the scheduler can forward TBTPs.
        void SetNccMac(NccMac* mac)
        {
            m_nccMac = mac;
        }

        // Instantiate and configure the SuperFrame object from the current configuration.
        void CreateSuperframe();

        // Return the superframe object that holds all frame and carrier allocations.
        SuperFrame* GetSuperframe()
        {
            return m_superframe;
        }

        // Perform one-time initialisation: set up threads, timers, and the superframe structure.
        void Initialize();

        // Register a new UT by address so the scheduler allocates resources for it next round.
        void AddUt(Address utID);

        // Register a UT together with the socket descriptor used to send TBTPs to it.
        // If initState is non-null, the new UT's Dama is seeded with it (used to carry a
        // UT's in-flight RBDC/VBDC demand across a handover so the new beam scheduler
        // doesn't fall back to CRA-only until the next CR arrives).
        void AddUt(int sock, Address utID, const DamaState* initState = nullptr);

        // Deregister a UT so it no longer receives allocations in subsequent superframes.
        void RemoveUt(Address utID);

        // Return the number of UTs currently tracked by this scheduler.
        uint32_t GetUtNum()
        {
            return m_utInfos.size();
        }

        // Return the DAMA state object for the specified UT.
        Dama* GetDama(Address utID);

        // Process an incoming capacity-request control message from a UT.
        void UtCrReceived(Address addr, Packet* pkt);

        // Trigger a scheduling run after the given propagation delay (seconds).
        void Schedule(double delay);

        // Launch the scheduling thread that fires periodically at the given start offset.
        void StartSchedlThread(double schedl_start_d);

        // Pull pending CR messages from each UT info record and update its DAMA state.
        void UpdateDamaWithReqs();

        // Run the pre-allocation pass that reserves CRA and minimum-RBDC symbols.
        void DoPreResourceAllocation();

        // Feed the per-UT time-slot allocation results back into each UT's DAMA state.
        void UpdateDamaWithAlloc(Frame::UtAllocInfoContainer_t utAllocs);

        // Store a reference to the NCC network device used to transmit TBTP messages.
        void SetNetDev(NccNetDev* netDev)
        {
            m_netDev = netDev;
        }

        // Create and return a new C/N0 estimator configured with the current estimation mode and window.
        CnoEstimator* CreateCnoEstimator();

        // Update the C/N0 estimate for a UT, used for waveform selection in the next round.
        void UpdateUtCno(Address utId, double cno);

        // Record that a TBTP has been transmitted so round-trip timing can be tracked.
        void TbtpSent(TbtpCtrlMsg* tbtp);

        // Send a CMT (Correction Message for Timing) to a UT via the given socket.
        void SendCmtMessage(int sock, Address utAddr, double timeReceived);

        // Return true if the address belongs to an already-registered or pending UT.
        bool HasUT(Address utAddr)
        {
            std::lock_guard<NccMutex> lock(m_pendingUtsAddMutex);
            if(m_utInfos.find(utAddr) != m_utInfos.end() || m_pendingUtsAdd.find(utAddr.GetAddressVal()) != m_pendingUtsAdd.end()) return true;
            return false;
        }

        // Execute the Python post-processing script to regenerate performance figures.
        static void runPythonScript()
        {
            system(("python3 " + GetBasePath() + "/../src/gen_figs.py").c_str());
        }

        // Return the random-access slot index assigned to a UT for its next transmission attempt.
        uint32_t GetUtRaIdx(Address addr)
        {
            return m_utRaIdx[addr];
        }

    private:

        // Per-UT state held by the scheduler: DAMA object, pending CRs, and C/N0 estimator.
        class SatUtInfo
        {
            public:

                // Construct SatUtInfo indicating whether control slots are enabled for this UT.
                SatUtInfo(bool controlSlotsEnabled, CnoEstimator* cnoEstimator) :
                m_controlSlotsEnabled(controlSlotsEnabled),
                m_cnoEstimator(cnoEstimator){};

                // Return the DAMA state object for this UT.
                Dama* GetDama() const;

                // Append a CR message to the pending queue to be processed at the next scheduling round.
                void AddCrMsg(CapacityRequestCtrlMsg* crMsg);

                // Drain the CR queue and apply each request to the DAMA state.
                void UpdateDamaFromCrs();

                // Set the absolute time at which this UT's next control slot should be generated.
                void SetControlSlotGenerationTime(double offset);

                // Return true when the current time matches this UT's control-slot generation time.
                bool IsControlSlotGenerationTime() const;

                // Store the DAMA object that tracks this UT's capacity requests.
                void SetDama(Dama* dam)
                {
                    dama = dam;
                }

                // Return the estimated C/N0 for this UT based on recent measurements.
                double GetCnoEstimation();

                // Add a new C/N0 measurement sample to the estimator.
                void AddCnoSample(double sample);

            private:

                Dama* dama;                                 // DAMA state machine tracking this UT's requests
                std::vector<CapacityRequestCtrlMsg*> crContainer; // queue of unprocessed CR messages
                bool m_controlSlotsEnabled;                 // whether periodic control slots are allocated for this UT
                double m_controlSlotGenerationTime;         // superframe time at which the next control slot is due
                CnoEstimator* m_cnoEstimator;               // estimator that smooths C/N0 samples for waveform selection
        };

        // Insert a SatUtInfo record into the active UT map.
        void AddUtInfo(Address utID, SatUtInfo* utInfo);

        typedef std::map<Address, std::shared_ptr<SatUtInfo>, Address::AddressCompare> UtInfoMap;
        UtInfoMap m_utInfos;            // per-UT scheduling state keyed by UT address
        uint32_t m_utCount;             // cached count of active UTs for quick access

        typedef std::pair<Address, Frame::FrameReq> UtReqInfoItem_t;
        typedef std::list<std::shared_ptr<UtReqInfoItem_t>> UtReqInfoContainer_t; // Bytes
        UtReqInfoContainer_t m_utRequestInfos;  // ordered list of pending UT requests for the current round
        bool m_controlSlotsEnabled;             // global flag enabling periodic control-slot allocation
        double m_controlSlotInterval;           // interval in seconds between consecutive control slots per UT
        uint32_t m_logonChannelIndex;           // index of the logon RA channel used for initial UT registration
        std::map<Address, uint32_t, Address::AddressCompare> m_utRaIdx; // last RA slot index assigned per UT

        LOG* m_log;                             // logger for beam-scheduler events
        bool m_schedl;                          // flag controlling whether the scheduling thread should keep running
        SuperFrame* m_superframe;               // superframe object that holds all frame and carrier allocations
        std::map<Address, std::pair<double, uint64_t>, Address::AddressCompare> m_damaAccum; // accumulated DAMA bytes per UT for statistics
        uint64_t m_superframeCount;             // running count of superframes processed, used as a sequence number
        NccMac* m_nccMac;                       // NCC MAC layer used to forward generated TBTPs
        NccNetDev* m_netDev;                    // network device used to send TBTP and CMT control messages

        int32_t m_gwSock;                       // socket descriptor for the gateway control-plane connection

        CnoEstimator::EstimationMode m_cnoEstimatorMode; // estimation algorithm (e.g. sliding window, EMA)
        double m_cnoEstimationWindow;           // time window in seconds over which C/N0 samples are averaged

        std::map<uint32_t, TbtpCtrlMsg*> m_tbtps; // <sf counter, tbtp>

        // Bundles the address, scheduling state, and request item for a UT that has not yet been activated.
        struct PendingUtData
        {
            Address utIp;                           // IP address of the UT waiting to be added
            SatUtInfo* utInfo;                      // pre-allocated scheduling state for the pending UT
            std::shared_ptr<UtReqInfoItem_t> reqInfoItem; // initial request record to be queued on activation
        };

        std::map<std::string, PendingUtData> m_pendingUtsAdd;  // UTs awaiting activation, keyed by string address
        NccMutex m_pendingUtsAddMutex;                         // protects m_pendingUtsAdd from concurrent access

        std::vector<Address> m_pendingUtsRmv;   // UTs queued for removal at the next scheduling boundary
        NccMutex m_pendingUtsRmvMutex;          // protects m_pendingUtsRmv from concurrent access

        // Promote pending-add UTs to active and remove pending-remove UTs from the scheduler.
        void CheckUtsPending();

        // Comparator that orders UT requests by C/N0 so high-quality links are scheduled first.
        class CnoCompare
        {
            public:

                // Construct the comparator with a reference to the live UT info map.
                CnoCompare(const UtInfoMap& utInfoMap)
                : m_utInfoMap(utInfoMap)
                {
                }

                // The UT with the largest CNO has the highest allocation priority
                bool operator()(std::shared_ptr<UtReqInfoItem_t> utReqInfo1, std::shared_ptr<UtReqInfoItem_t> utReqInfo2)
                {
                    double result = false;

                    double cnoFirst = m_utInfoMap.at(utReqInfo1->first)->GetCnoEstimation();
                    double cnoSecond = m_utInfoMap.at(utReqInfo2->first)->GetCnoEstimation();

                    if (!std::isnan(cnoFirst))
                    {
                        if (std::isnan(cnoSecond))
                        {
                            result = false;
                        }
                        else
                        {
                            result = (cnoFirst < cnoSecond);
                        }
                    }

                    return result;
                }

            private:

                const UtInfoMap& m_utInfoMap; // reference to the active UT map for C/N0 look-up
        };

        // CNO statistic
        double m_cnoSum;    // running sum of C/N0 samples used to compute the long-term average
        double m_cnoCount;  // number of C/N0 samples accumulated since the last reset
        double m_avgCno;    // current long-term average C/N0 across all active UTs
};

}
