#pragma once
#include "Includes.hpp"

#include "address.hpp"

namespace tron
{

class NccCore;
class NccNetDev;
class LOG;
class Packet;

// Embedded replacement for the mininet-v2 NccMac: this POC has exactly one UT on one
// beam reachable over a single UART link, so everything the original NccMac did for
// multi-GW routing, TUN/iperf data-plane forwarding, heartbeat/handover, and the
// rx-queue/condvar/dedicated-thread pipeline is dropped. What's left is the part
// BeamScheduler and the UART dispatch task actually need: decode an incoming Packet,
// dispatch LOGON/CAPACITY_REQUEST to NccCore, and answer a logon with a
// LogonResponse. TBTP transmission itself goes through NccNetDev::SendControlMsg,
// called directly by BeamScheduler (see beamScheduler.cpp) — NccMac is not on that
// path in the original code either (its SendTbtpPktToGw is unused there).
class NccMac
{
    public:

        NccMac();

        // Wires the NccCore so the MAC can forward logons/capacity requests
        void SetNccCore(NccCore* nccCore);

        // Attaches the logger instance used for all NCC MAC-layer output
        void SetLog(LOG* log);

        // Returns the logger so other components (BeamScheduler) can share the same instance
        LOG* GetLog()
        {
            return m_log;
        }

        // Stores the NCC's own MAC/IP address used in outgoing frame headers
        void SetAddress(Address addr)
        {
            m_address = addr;
        }

        // Returns the NCC's own MAC/IP address
        Address GetAddress()
        {
            return m_address;
        }

        // Wires the network device abstraction so SendLogonResponse can reach the UART link
        void SetNetDev(NccNetDev* netDev)
        {
            m_netDev = netDev;
        }

        // Entry point for a fully-decoded Packet arriving from the UART link. Single-link,
        // single-beam build: `sock` is a placeholder kept for interface symmetry with the
        // original code, not a real descriptor.
        void Receive(int sock, Packet* pkt);

        // Dispatches a decoded signaling packet: LOGON_CTRL_MSG registers the UT with the
        // (hardcoded satId=0, beamId=0) BeamScheduler and answers with a LogonResponse;
        // CAPACITY_REQUEST_CTRL_MSG is forwarded to NccCore::UtCrReceived.
        void ReceiveSignalingPacket(int sock, Packet* pkt);

        // Builds and sends a logon-response control message to the UT
        void SendLogonResponse(int sock, uint32_t raIdx, Address utAddr);

        // Extracts the UT node ID from the last octet of an IPv4 address (used as the
        // BitsCollector-free stand-in identity elsewhere ported code still calls this for)
        int GetUtId(std::string ip)
        {
            std::stringstream ss(ip);
            std::string seg;
            std::vector<int> parts;

            while (std::getline(ss, seg, '.'))
                parts.push_back(std::stoi(seg));

            if (parts.size() != 4)
                throw std::runtime_error("Invalid IP format");

            return parts[3];
        }

    private:

        NccCore* m_nccCore;    // Beam-scheduling core that owns the single BeamScheduler
        LOG* m_log;            // Logger shared across all NCC components
        Address m_address;     // This NCC's own address
        NccNetDev* m_netDev;   // Net-device abstraction used to send LogonResponse
};

}
