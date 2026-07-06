#include "Includes.hpp"

#include "NccApp.hpp"
#include "nccCore.hpp"
#include "nccMac.hpp"
#include "nccNetDev.hpp"
#include "beamScheduler.hpp"
#include "log.hpp"
#include "packet.hpp"
#include "packetTag.hpp"
#include "address.hpp"
#include "staticConfig.hpp"
#include "uartTransport.hpp"
#include "cmsis_os2.h"

// NccApp_Run() has extern "C" linkage (declared in NccApp.hpp) so freertos.c (plain
// C, CubeMX-generated) can call it directly. extern "C" names are not namespace-
// qualified for linkage purposes, so this is defined at global scope rather than
// inside `namespace tron` — everything it touches is still `tron::` types, just
// referenced with the prefix instead of from inside the namespace.

namespace
{

tron::NccCore* g_nccCore = nullptr;
tron::NccMac* g_nccMac = nullptr;
tron::NccNetDev* g_netDev = nullptr;
tron::BeamScheduler* g_beamScheduler = nullptr;

// This link is a direct point-to-point UART connection, not a routed IP network, so
// the NCC's "address" only needs to be a consistent, valid-looking dotted-IPv4
// identity embedded in outgoing packet tags (see NccNetDev::SendControlMsg) — it is
// never used to route or dial anything. The PC-side UT.cpp doesn't need to match
// this value for anything to work; it's purely a wire-format placeholder.
const std::string kNccAddress = "10.0.0.1";

void OnUartFrameReceived(std::vector<uint8_t>&& frame)
{
    tron::Packet* pkt = new tron::Packet();
    if (pkt->Deserialize(frame))
    {
        g_nccMac->Receive(0, pkt);
    }
    delete pkt;
}

void SchedulerTaskEntry(void* /*arg*/)
{
    // BeamScheduler::Schedule() (invoked by StartSchedlThread) loops forever
    // internally via `while (m_schedl)` + Time::Sleep(), so this task blocks here
    // for the scheduler's entire lifetime; it never returns in normal operation.
    g_beamScheduler->StartSchedlThread(2.0);
    for (;;) { osDelay(osWaitForever); }
}

} // namespace

void NccApp_Run()
{
    // Must happen before any FrameConf/SuperFrameConf/WaveformConf/Dama object is
    // constructed — they all read Config::GetInstance().GetValue(...) from their
    // constructors, and there's no filesystem to lazily load from on demand.
    tron::LoadStaticConfig();

    tron::LOG* nccLog = new tron::LOG("ncc/", "ncc_log", true);

    tron::Address nccAddr(kNccAddress, tron::AddressType::MAC48, static_cast<uint8_t>(kNccAddress.size()));

    g_nccCore = new tron::NccCore();
    g_nccCore->SetLog(nccLog);
    g_nccCore->SetAddress(nccAddr);
    g_nccCore->AddBeamScheduler(0, 0); // single beam: satId=0, beamId=0
    g_beamScheduler = g_nccCore->GetBeamScheduler(0, 0);

    g_netDev = new tron::NccNetDev();
    g_netDev->SetLog(nccLog);
    g_netDev->SetAddress(nccAddr);

    g_nccMac = new tron::NccMac();
    g_nccMac->SetLog(nccLog);
    g_nccMac->SetAddress(nccAddr);
    g_nccMac->SetNccCore(g_nccCore);
    g_nccMac->SetNetDev(g_netDev);

    g_beamScheduler->SetNccMac(g_nccMac);
    g_beamScheduler->SetNetDev(g_netDev);
    g_beamScheduler->Initialize();

    UartTransport_Init(OnUartFrameReceived);

    osThreadAttr_t schedulerTaskAttr = {0};
    schedulerTaskAttr.name = "NccScheduler";
    schedulerTaskAttr.stack_size = 4096;
    schedulerTaskAttr.priority = osPriorityNormal;
    osThreadNew(SchedulerTaskEntry, nullptr, &schedulerTaskAttr);
}
