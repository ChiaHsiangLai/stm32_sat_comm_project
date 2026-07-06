#pragma once
#include "Includes.hpp"

#include "address.hpp"

namespace tron
{

class BeamScheduler;
class LOG;
class Packet;
struct DamaState;

class NccCore
{
    public:

        NccCore();

        // Attaches the logger instance used for core scheduling diagnostics
        void SetLog(LOG* log);

        // Registers a new UT on the specified beam and associates it with its physical socket.
        // If initState is non-null, the new UT's Dama is seeded with it (see
        // BeamScheduler::AddUt) to carry RBDC/VBDC demand across a handover.
        void AddUt(int sock, Address utID, int32_t satID, int32_t beamID, const DamaState* initState = nullptr);

        // Deregisters a UT from the beam when it disconnects or hands over
        void RemoveUt(Address utID, int32_t satID, int32_t beamID);

        // Creates and registers a BeamScheduler for the given satellite/beam pair
        void AddBeamScheduler(int32_t satID, int32_t beamID);

        // Returns the BeamScheduler responsible for the specified satellite/beam pair
        BeamScheduler* GetBeamScheduler(int32_t satID, int32_t beamID);

        // Stores the NCC's own address for use in scheduling messages
        void SetAddress(Address addr);

        // Returns the NCC's own address
        Address GetAddress();

        // Delivers a capacity-request packet from utAddr to the appropriate beam scheduler
        void UtCrReceived(Address utAddr, uint32_t satID, uint32_t beamID, Packet* pkt);

        // Updates the C/N0 measurement for sourceMac so the scheduler can adapt modcod
        void UtCnoUpdated(uint32_t satId, uint32_t beamId, Address sourceMac, double cno);

        // Launches the periodic scheduling task for the specified satellite/beam pair
        void StartSchlTask(int32_t satID, int32_t beamID);

    private:

        // Maps (satID, beamID) pairs to their respective beam schedulers for O(1) lookup
        std::map<std::tuple<int32_t, int32_t>, std::unique_ptr<BeamScheduler>> m_beamSchedulers;
        Address m_address; // This NCC's own IP address, embedded in outgoing scheduling messages
        LOG* m_log;        // Logger shared across all core scheduling operations
};

}
