#pragma once
#include "Includes.hpp"

#include "controlMessage.hpp"
#include "address.hpp"

namespace tron
{

class LOG;

// Embedded replacement for the mininet-v2 NccNetDev. The original split framing
// across two stages (NccNetDev::SendControlMsg queues a Packet with CtrlMsgTag +
// E2EAddressTag onto an LLC flow queue; NccMac::StartTransmission's TX thread later
// dequeues it, adds MacAddressTag + PacketIdTag + SendTimeTag, and calls
// NccPhy::Unicast). With one UT on one UART link there is no flow queue or GW
// fan-out to speak of, so both stages are collapsed into a single synchronous call
// that builds the identical four-tag packet the original produced on the wire and
// hands it straight to UartTransport's framed write. This is the only seam
// BeamScheduler actually calls (see beamScheduler.cpp's use of m_netDev), so
// beamScheduler.cpp needs no changes for this to work.
class NccNetDev
{
    public:

        NccNetDev() : m_pktId(0) {}

        // Serialises ctrlMsg into a Packet (matching the original's on-wire tag set) and
        // writes it out over the UART link. Takes ownership of ctrlMsg and deletes it once
        // serialized (the original leaked it — Packet::AddMsg only copies the serialized
        // bytes, never keeps the pointer — which is fine for a short-lived simulation
        // process but not for a long-running embedded one).
        void SendControlMsg(int sock, std::string destAddrVal, CtrlMsg* ctrlMsg);

        // Attaches the logger instance used for net-device diagnostics
        void SetLog(LOG* log)
        {
            m_log = log;
        }

        // Stores the NCC's own address so outgoing frames can be properly sourced
        void SetAddress(Address addr)
        {
            m_address = addr;
        }

    private:

        LOG* m_log;             // Logger for net-device events
        Address m_address;      // This NCC's own address, used as the source in outgoing frames
        uint32_t m_pktId;       // Monotonically increasing packet sequence number (PacketIdTag)
};

}
