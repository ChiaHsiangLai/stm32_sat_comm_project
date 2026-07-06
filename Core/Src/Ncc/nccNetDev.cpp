#include "Includes.hpp"

#include "nccNetDev.hpp"
#include "packet.hpp"
#include "packetTag.hpp"
#include "log.hpp"
#include "time.hpp"
#include "uartTransport.hpp"

namespace tron
{

void
NccNetDev::SendControlMsg(int /*sock*/, std::string destAddrVal, CtrlMsg* ctrlMsg)
{
    Packet* pkt = new Packet();
    pkt->AddMsg(*ctrlMsg); // serialize ctrlMsg

    auto ctrlTag = std::make_unique<CtrlMsgTag>();
    ctrlTag->SetMsgType(ctrlMsg->GetCtrlMsgType());
    pkt->AddTag(std::move(ctrlTag));

    auto e2eAddrTag = std::make_unique<E2EAddressTag>(m_address.GetAddressVal(), destAddrVal, m_address.GetAddressType());
    pkt->AddTag(std::move(e2eAddrTag));

    auto macAddrTag = std::make_unique<MacAddressTag>(m_address.GetAddressVal(), destAddrVal, m_address.GetAddressType());
    pkt->AddTag(std::move(macAddrTag));

    auto pktIdTag = std::make_unique<PacketIdTag>();
    pktIdTag->SetPktID(m_pktId++);
    pkt->AddTag(std::move(pktIdTag));

    auto sendTimeTag = std::make_unique<SendTimeTag>();
    sendTimeTag->SetTime(Time::Now());
    pkt->AddTag(std::move(sendTimeTag));

    std::vector<uint8_t> buf;
    pkt->Serialize(buf);
    UartTransport_Send(buf);

    m_log->WriteToFile("[NCC NetDev] Sent " + GetCtrlMsgTypeName(ctrlMsg->GetCtrlMsgType()) + " over UART link !!\n");

    delete pkt;
    delete ctrlMsg;
}

}
