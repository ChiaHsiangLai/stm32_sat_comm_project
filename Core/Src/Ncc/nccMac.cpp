#include "Includes.hpp"

#include "packet.hpp"
#include "packetTag.hpp"
#include "controlMessage.hpp"
#include "beamScheduler.hpp"
#include "nccCore.hpp"
#include "log.hpp"
#include "nccMac.hpp"
#include "nccNetDev.hpp"

namespace tron
{

NccMac::NccMac()
{
}

void
NccMac::SetNccCore(NccCore* nccCore)
{
    m_nccCore = nccCore;
}

void
NccMac::SetLog(LOG* log)
{
    m_log = log;
}

void
NccMac::Receive(int sock, Packet* pkt)
{
    if (pkt->PeekTag<CtrlMsgTag>())
    {
        ReceiveSignalingPacket(sock, pkt);
    }
}

void
NccMac::ReceiveSignalingPacket(int sock, Packet* pkt)
{
    // Single-UT, single-beam build: there is no routing table (only ever one
    // beam), so satId/beamId are always (0, 0) instead of being looked up from
    // a UT address -> beam mapping.
    const int32_t satID = 0;
    const int32_t beamID = 0;

    CtrlMsgType type = pkt->PeekTag<CtrlMsgTag>()->GetMsgType();
    switch (type)
    {
        case CtrlMsgType::LOGON_CTRL_MSG:
            {
                E2EAddressTag* e2eAddrTag = pkt->PeekTag<E2EAddressTag>();

                std::ostringstream oss;
                oss << "[NCC MAC] Received logon message from address : " << e2eAddrTag->GetSourceAddrVal() << "\n";
                m_log->WriteToFile(oss.str());

                Address utAddr(e2eAddrTag->GetSourceAddrVal(), e2eAddrTag->GetAddrType(), e2eAddrTag->GetSrcAddrLen());

                BeamScheduler* beamSchlr = m_nccCore->GetBeamScheduler(satID, beamID);
                if (beamSchlr)
                {
                    if (!beamSchlr->HasUT(utAddr))
                    {
                        m_nccCore->AddUt(sock, utAddr, satID, beamID);
                    }
                    uint32_t raIdx = beamSchlr->GetUtRaIdx(utAddr);
                    SendLogonResponse(sock, raIdx, utAddr);
                }

                break;
            }
        case CtrlMsgType::CAPACITY_REQUEST_CTRL_MSG:
            {
                E2EAddressTag* e2eAddrTag = pkt->PeekTag<E2EAddressTag>();
                Address utAddr(e2eAddrTag->GetSourceAddrVal(), e2eAddrTag->GetAddrType(), e2eAddrTag->GetSrcAddrLen());

                std::ostringstream oss;
                oss << "[NCC MAC] Received CR message from address : " << utAddr.GetAddressVal() << "\n";
                m_log->WriteToFile(oss.str());

                m_nccCore->UtCrReceived(utAddr, satID, beamID, pkt);

                break;
            }
        default:
            m_log->WriteToFile("[NCC MAC] No control packet !!\n");
            break;
    }
}

void
NccMac::SendLogonResponse(int sock, uint32_t raIdx, Address utAddr)
{
    LogonResponseCtrlMsg* response = new LogonResponseCtrlMsg();
    response->SetRaChannel(true, raIdx);

    m_netDev->SendControlMsg(sock, utAddr.GetAddressVal(), response);

    m_log->WriteToFile("[NCC MAC] Send LOGON_RESPONSE_CTRL_MSG packet !!\n");
}

}
