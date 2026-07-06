#include "Includes.hpp"

#include "controlMessage.hpp"
#include "address.hpp"
#include "packet.hpp"
#include "log.hpp"
#include "beamScheduler.hpp"
#include "Dama.hpp"
#include "nccMac.hpp"
#include "superframe.hpp"
#include "superframeConf.hpp"
#include "frameConf.hpp"
#include "nccNetDev.hpp"
#include "cnoEstimator.hpp"
#include "time.hpp"
#include "waveform.hpp"
#include "waveformconf.hpp"

namespace tron
{

BeamScheduler::BeamScheduler() :
m_controlSlotsEnabled(false),
m_controlSlotInterval(1.0),
m_cnoEstimatorMode(CnoEstimator::EstimationMode::LAST),
m_cnoEstimationWindow(1.0),
m_cnoSum(0.0),
m_cnoCount(0.0),
m_avgCno(0.0),
m_utCount(0),
m_schedl(false)
{
    m_utInfos.clear();
    m_pendingUtsAdd.clear();
    m_pendingUtsRmv.clear();
}

void
BeamScheduler::SetLog(LOG* log)
{
    m_log = log;
}

LOG*
BeamScheduler::GetLog()
{
    return m_log;
}

void
BeamScheduler::CreateSuperframe()
{
    // create superframe
    SuperFrameConf* sfconf = new SuperFrameConf();
    m_superframe = new SuperFrame(sfconf,m_log->GetFilePath());

    LOG* sfLog = new LOG(m_log->GetFilePath(),"superframeLogFile");
    m_superframe->SetLog(sfLog);
}

void
BeamScheduler::Initialize()
{
    // create superframe
    CreateSuperframe();

    // StartSchedlThread();
}

void
BeamScheduler::AddUt(Address utID)
{    
    // UT information
    CnoEstimator* cnoEstimator = CreateCnoEstimator();
    SatUtInfo* utInfo = new SatUtInfo(m_controlSlotsEnabled,cnoEstimator);
    Dama* dama = new Dama();
    utInfo->SetDama(dama);
    utInfo->SetControlSlotGenerationTime(m_controlSlotInterval);
    AddUtInfo(utID, utInfo);
    
    // UT request information
    uint32_t rcCount = GetDama(utID)->GetRcCount();
    Frame::FrameReqItemContainer_t reqItems;
    for (uint8_t i = 0; i < rcCount; i++)
    {
        Frame::FrameReqItem reqItem;
        reqItems.push_back(reqItem);
    }
    Frame::FrameReq utReq(reqItems);
    utReq.m_cno = NAN;
    utReq.m_address = utID;
    auto item = std::make_shared<UtReqInfoItem_t>(utID,utReq);
    m_utRequestInfos.push_back(item);
}

// void
// BeamScheduler::AddUt(int sock, Address utID)
// {
//     if(m_utInfos.find(utID) != m_utInfos.end()) return;
    
//     // UT information
//     CnoEstimator* cnoEstimator = CreateCnoEstimator();
//     SatUtInfo* utInfo = new SatUtInfo(m_controlSlotsEnabled,cnoEstimator);
//     Dama* dama = new Dama();
//     utInfo->SetDama(dama);
//     utInfo->SetControlSlotGenerationTime(m_controlSlotInterval);
//     AddUtInfo(utID, utInfo);
    
//     // UT request information
//     uint32_t rcCount = GetDama(utID)->GetRcCount();
//     Frame::FrameReqItemContainer_t reqItems;
//     for (uint8_t i = 0; i < rcCount; i++)
//     {
//         Frame::FrameReqItem reqItem;
//         reqItems.push_back(reqItem);
//     }
//     Frame::FrameReq utReq(reqItems);
//     utReq.m_cno = NAN;
//     utReq.m_address = utID;
//     auto item = std::make_shared<UtReqInfoItem_t>(utID,utReq);
//     m_utRequestInfos.push_back(item);

//     // random RA channel
//     uint8_t raCount = m_superframe->GetSuperframeConf()->GetRaChannelCount();
//     uint32_t raIdx_min = 0, raIdx_max = raCount-1;
//     static std::random_device rd;  // Seed
//     static std::mt19937 gen(rd()); // Mersenne Twister engine
//     std::uniform_int_distribution<uint32_t> dist(raIdx_min,raIdx_max);
//     uint32_t raIdx = dist(gen);
    
//     m_logonChannelIndex = raIdx_max + 1;

//     m_nccMac->SendLogonResponse(sock,raIdx,utID);
//     m_gwSock = sock;

//     m_log->WriteToFile("Add UT " + utID.GetAddressVal() + " success !!\n");
    
//     // when ut logon, startup Schedule() thread
//     if(!m_schedl)
//     {
//         StartSchedlThread();
//     }
// }

void
BeamScheduler::AddUt(int sock, Address utAddr, const DamaState* initState)
{
    std::lock_guard<NccMutex> lock(m_pendingUtsAddMutex);

    // UT information
    CnoEstimator* cnoEstimator = CreateCnoEstimator();
    SatUtInfo* utInfo = new SatUtInfo(m_controlSlotsEnabled,cnoEstimator);
    Dama* dama = new Dama();
    if (initState)
        dama->SetState(*initState);
    utInfo->SetDama(dama);
    utInfo->SetControlSlotGenerationTime(m_controlSlotInterval);
    
    // UT request information
    uint32_t rcCount = dama->GetRcCount();
    Frame::FrameReqItemContainer_t reqItems;
    for (uint8_t i = 0; i < rcCount; i++)
    {
        Frame::FrameReqItem reqItem;
        reqItems.push_back(reqItem);
    }
    Frame::FrameReq utReq(reqItems);
    utReq.m_cno = NAN;
    utReq.m_address = utAddr;
    auto item = std::make_shared<UtReqInfoItem_t>(utAddr,utReq);

    if(m_schedl)
    {
        PendingUtData pending;
        pending.utIp = utAddr;
        pending.utInfo = utInfo;
        pending.reqInfoItem = item;
        m_pendingUtsAdd.insert(std::make_pair(utAddr.GetAddressVal(),pending));
        std::cout << "Add UT to pending\n";
    }
    else
    {
        AddUtInfo(utAddr,utInfo);
        m_utRequestInfos.push_back(item);
    }
    
    // random RA channel
    uint8_t raCount = m_superframe->GetSuperframeConf()->GetRaChannelCount();
    uint32_t raIdx_min = 0, raIdx_max = raCount-1;
    static std::random_device rd;  // Seed
    static std::mt19937 gen(rd()); // Mersenne Twister engine
    std::uniform_int_distribution<uint32_t> dist(raIdx_min,raIdx_max);
    uint32_t raIdx = dist(gen);
    m_utRaIdx[utAddr] = raIdx;
    
    m_logonChannelIndex = raIdx_max + 1;

    m_gwSock = sock;

    m_utCount++;

    m_log->WriteToFile("Add UT " + utAddr.GetAddressVal() + " success !!\n");
}

void
BeamScheduler::CheckUtsPending()
{
    std::lock_guard<NccMutex> lock1(m_pendingUtsAddMutex);
    for (auto& data : m_pendingUtsAdd)
    {
        AddUtInfo(data.second.utIp, data.second.utInfo);
        m_utRequestInfos.push_back(data.second.reqInfoItem);
    }
    m_pendingUtsAdd.clear();

    std::lock_guard<NccMutex> lock2(m_pendingUtsRmvMutex);
    for (auto& utIp : m_pendingUtsRmv)
    {
        m_utInfos.erase(utIp);

        for (auto it = m_utRequestInfos.begin(); it != m_utRequestInfos.end();)
        {
            if ((*it)->first.GetAddressVal() == utIp.GetAddressVal())
                it = m_utRequestInfos.erase(it);
            else
                ++it;
        }
    }
    m_pendingUtsRmv.clear();
}

// void
// BeamScheduler::RemoveUt(Address utID)
// {
//     m_utInfos.erase(utID);

//     for (auto it = m_utRequestInfos.begin(); it != m_utRequestInfos.end();)
//     {
//         if ((*it)->first.GetAddressVal() == utID.GetAddressVal())
//             it = m_utRequestInfos.erase(it);
//         else
//             ++it;
//     }
// }

void
BeamScheduler::RemoveUt(Address utID)
{
    std::lock_guard<NccMutex> lock(m_pendingUtsRmvMutex);
    m_pendingUtsRmv.push_back(utID);
}

CnoEstimator*
BeamScheduler::CreateCnoEstimator()
{
    CnoEstimator* estimator = NULL;

    switch (m_cnoEstimatorMode)
    {
        case CnoEstimator::LAST:
        case CnoEstimator::MINIMUM:
        case CnoEstimator::AVERAGE:
            estimator = new CnoEstimator(m_cnoEstimatorMode,m_cnoEstimationWindow);
            break;
        default:
            std::cout << "Not supported C/N0 estimation mode!!!\n";
            break;
    }

    return estimator;
}

Dama*
BeamScheduler::GetDama(Address utID)
{
    return m_utInfos.find(utID)->second->GetDama();
}

void
BeamScheduler::UtCrReceived(Address addr, Packet* pkt)
{
    auto crMsg = pkt->GetMsg<CapacityRequestCtrlMsg>();

    auto it = m_utInfos.find(addr);
    if (it != m_utInfos.end())
    {
        it->second->AddCrMsg(crMsg);
    }
    else
    {
        std::lock_guard<NccMutex> lock(m_pendingUtsAddMutex);
        auto pendingIt = m_pendingUtsAdd.find(addr.GetAddressVal());
        if (pendingIt == m_pendingUtsAdd.end()) return;
        pendingIt->second.utInfo->AddCrMsg(crMsg);
    }

    std::ostringstream oss;
    oss << "[Beam scheduler] Receive CR packet from NCC MAC, then store it to container!!" << std::endl;
    auto cr = pkt->GetMsg<CapacityRequestCtrlMsg>();
    for (const auto& entry : cr->GetData()->CRMessage)
    {
        uint8_t rc_index = entry.first.first;
        CapacityCategory cc = entry.first.second;
        uint16_t value = entry.second;
        oss << "[Beam scheduler] RC_index: " << static_cast<int>(rc_index)
            << ", CapacityCategory: " << GetCCName(cc)
            << ", Value: " << value << " kbps" << std::endl;
    }
    m_log->WriteToFile(oss.str());
}

Dama*
BeamScheduler::SatUtInfo::GetDama() const
{
    return dama;
}

void
BeamScheduler::UpdateUtCno(Address utId, double cno)
{
    if (m_utInfos.find(utId) != m_utInfos.end())
    {
        m_utInfos[utId]->AddCnoSample(cno);
    }
}

bool
BeamScheduler::SatUtInfo::IsControlSlotGenerationTime() const
{
    bool isGenerationTime = false;

    if (m_controlSlotsEnabled && (m_controlSlotGenerationTime <= Time::Now()))
    {
        isGenerationTime = true;
    }

    return isGenerationTime;
}

void
BeamScheduler::SatUtInfo::AddCnoSample(double sample)
{
    m_cnoEstimator->AddSample(sample);
}

void
BeamScheduler::SatUtInfo::SetControlSlotGenerationTime(double offset) // control time slot is generated periodically with period offset
{
    m_controlSlotGenerationTime = Time::Now() + offset;
}

void
BeamScheduler::SatUtInfo::AddCrMsg(CapacityRequestCtrlMsg* crMsg)
{
    crContainer.push_back(crMsg);
}

void
BeamScheduler::SatUtInfo::UpdateDamaFromCrs()
{
    if (!crContainer.empty())
    {
        std::map<uint8_t, uint16_t> rbdcKbps;

        for (CapacityRequestCtrlMsg* cr : crContainer)
        {
            for (const auto& entry : cr->GetData()->CRMessage)
            {
                uint8_t rc_index = entry.first.first;
                CapacityCategory cc = entry.first.second;
                uint16_t val = entry.second;
                if (cc == CapacityCategory::DA_RBDC)
                {
                    rbdcKbps[rc_index] += val;
                }
                else if (cc == CapacityCategory::DA_VBDC)
                {
                    dama->ResetVolumeBacklogPersistence();
                    dama->UpdateVbdcBytes(rc_index, val);
                }
                else if (cc == CapacityCategory::DA_AVBDC)
                {
                    dama->ResetVolumeBacklogPersistence();
                    dama->SetVbdcBytes(rc_index, val);
                }
                
            }
        }

        for (std::map<uint8_t, uint16_t>::iterator i = rbdcKbps.begin(); i != rbdcKbps.end(); i++)
        {
            dama->ResetDynamicRatePersistence();
            dama->UpdateRbdckbps(i->first, i->second);
        }

        crContainer.clear();
    }
}

double
BeamScheduler::SatUtInfo::GetCnoEstimation()
{
    return m_cnoEstimator->GetCnoEstimation();
}

void
BeamScheduler::AddUtInfo(Address utID, SatUtInfo* utInfo)
{
    auto it = m_utInfos.find(utID);
    std::ostringstream oss;
    if (it == m_utInfos.end())
    {
        m_utInfos.insert(std::make_pair(utID,utInfo));
        oss << "[Beam scheduler] UT " << utID.GetAddressVal() << " information adding success !!\n";
    }
    else
    {
        oss << "[Beam scheduler] UT " << utID.GetAddressVal() << " information already exists !!\n";
    }
    m_log->WriteToFile(oss.str());
    std::cout << oss.str();
}

void
BeamScheduler::UpdateDamaWithReqs()
{
    m_log->WriteToFile("[Beam scheduler] UT DAMA update start.\n");

    double frameBw = m_superframe->GetSuperframeConf()->GetFrameConf(1)->GetBandwidth();

    std::ostringstream oss;
    for (auto& utreq : m_utRequestInfos)
    {      
        std::string fileName = "UT_" + utreq->first.GetAddressVal()+ "_reqPerRC_kbps";

        // update dama with req
        m_utInfos.at(utreq->first)->UpdateDamaFromCrs();

        // set control slot generation on or off
        utreq->second.m_generateCtrlSlot = m_utInfos.at(utreq->first)->IsControlSlotGenerationTime();

        // use the dama to update the utReqInfo for resource al ation
        Dama* dam = GetDama(utreq->first);
        uint32_t rc_count = dam->GetRcCount();
        double totalDamaKbps = 0.0;
        for(uint8_t i = 0; i < rc_count; i++)
        {
            double sf_duration = m_superframe->GetSuperframeConf()->GetDuration();
            utreq->second.m_reqPerRc[i].m_craBytes = dam->GetcraKbps(i)*1000*sf_duration/8;
            utreq->second.m_reqPerRc[i].m_minRbdcBytes = dam->GetMinRbdcKbps(i)*1000*sf_duration/8;
            utreq->second.m_reqPerRc[i].m_rbdcBytes = dam->GetrbdcKbps(i)*1000*sf_duration/8;
            utreq->second.m_reqPerRc[i].m_vbdcBytes = dam->GetvbdcBytes(i);

            oss << "[Beam scheduler] UT: " <<  utreq->first.GetAddressVal()
            << ", RC_index: " << static_cast<int>(i)
            << ", CRA: " << utreq->second.m_reqPerRc[i].m_craBytes
            << ", MinRBDC: " << utreq->second.m_reqPerRc[i].m_minRbdcBytes
            << ", RBDC: " << utreq->second.m_reqPerRc[i].m_rbdcBytes
            << ", VBDC: " << utreq->second.m_reqPerRc[i].m_vbdcBytes << " bytes" << std::endl;

            m_log->WriteToFile(std::to_string(dam->GetcraKbps(i)) + " " + std::to_string(dam->GetMinRbdcKbps(i)) + " " +
                std::to_string(dam->GetrbdcKbps(i)) + " " + std::to_string(dam->GetvbdcBytes(i)) + "\n", m_log->GetFilePath(), fileName);

            if (i != 0) totalDamaKbps += dam->GetcraKbps(i) + dam->GetrbdcKbps(i);
        }

        // Timestamped DAMA rate log (CRA + RBDC across all RCs)
        uint32_t utId = m_nccMac->GetUtId(utreq->first.GetAddressVal());
        double damaNow = Time::Now();
        std::string damaBase = m_nccMac->GetLog()->GetFilePath() + "ut" + std::to_string(utId) + "_statistic/ncc_dama";
        {
            std::ostringstream damaOss;
            damaOss << std::fixed << std::setprecision(5) << damaNow << " " << totalDamaKbps << "\n";
            m_log->WriteToFile(damaOss.str(), m_log->GetFilePath(), damaBase);
        }

        auto& acc = m_damaAccum[utreq->first];
        acc.first  += totalDamaKbps;
        acc.second += 1;
        double damaLongTermKbps = acc.first / static_cast<double>(acc.second);
        {
            std::ostringstream damaLtOss;
            damaLtOss << std::fixed << std::setprecision(5) << damaNow << " " << damaLongTermKbps << "\n";
            m_log->WriteToFile(damaLtOss.str(), m_log->GetFilePath(), damaBase + "_long_term");
        }
    }
    m_log->WriteToFile(oss.str());

    m_log->WriteToFile("[Beam scheduler] UT DAMA update complete.\n");
}

void
BeamScheduler::UpdateDamaWithAlloc(Frame::UtAllocInfoContainer_t utAllocs)
{
    m_log->WriteToFile("[Beam scheduler] UT DAMA reset after allocation.\n");
    
    for (auto& utreq : m_utRequestInfos)
    {
        // vbdc dama update based on allocation
        Dama* dam = GetDama(utreq->first);
        uint32_t rc_count = dam->GetRcCount();
        
        if (utAllocs.find(utreq->first) != utAllocs.end())
        {
            // update time to send next control slot, if control slot is allocated
            if (utAllocs.find(utreq->first)->second.second)
            {
                m_utInfos.at(utAllocs.find(utreq->first)->first)->SetControlSlotGenerationTime(m_controlSlotInterval);
            }
            
            for(uint8_t i = 0; i < rc_count; i++)
            {
                double sf_duration = m_superframe->GetSuperframeConf()->GetDuration();
                auto rateBasedBytes = ((dam->GetcraKbps(i) + dam->GetrbdcKbps(i))*1000*sf_duration)/8;
                auto totalAlloc = utAllocs[utreq->first].first[i]; // bytes
                auto vbdcAlloc = totalAlloc - rateBasedBytes; // additional bytes
                if (vbdcAlloc >= 0)
                {
                    auto vbdcSet = 0;
                    if(dam->GetvbdcBytes(i) > vbdcAlloc)
                    {
                        auto vbdcSet = dam->GetvbdcBytes(i) - vbdcAlloc;
                    }
                    dam->SetVbdcBytes(i,vbdcSet);
                }

                // update persistence para
                // if the persistence para = 0, set the dama of rbdc and vbdc to zro.
            }
            dam->DecrementDynamicRatePersistence();
            dam->DecrementVolumeBacklogPersistence();
        }
    }

    m_log->WriteToFile("[Beam scheduler] UT DAMA reset complete.\n");
}

void
BeamScheduler::StartSchedlThread(double schedl_start_d)
{
    // get the first scheduled superframe
    double sf_duration = m_superframe->GetSuperframeConf()->GetDuration();
    m_superframeCount = std::ceil(Time::Now()/sf_duration) + schedl_start_d;
    // get the next superframe start = schel_start_t
    uint64_t nextSf = static_cast<uint64_t>(std::ceil(Time::Now()/sf_duration));
    double next_schel_start_time = nextSf*sf_duration;
    
    // startup schedule thread
    m_schedl = true;
    
    // Embedded build: this runs as the body of a dedicated FreeRTOS task
    // (see NccApp.cpp) instead of spawning a std::thread. Schedule() itself
    // loops internally via `while (m_schedl)` + Time::Sleep(), so calling it
    // directly here blocks the calling task for the scheduler's lifetime.
    m_log->WriteToFile("[Beam scheduler] Scheduler start up !!\n");
    Schedule(next_schel_start_time);
}

void
BeamScheduler::Schedule(double next_schel_start_time)
{
    double schel_start_d = next_schel_start_time - Time::Now();
    if(schel_start_d > 0)
        Time::Sleep(schel_start_d);
    
    while (m_schedl)
    {           
        static uint8_t schedlCount = 1;

        std::ostringstream oss;
        oss << "[Beam scheduler] Schedule start (" << int(schedlCount) << ")\n";
        m_log->WriteToFile(oss.str());

        CheckUtsPending();

        double tbtp_proc_start_time = Time::Now();
        
        if (!m_utInfos.empty())
        {
            UpdateDamaWithReqs();

            DoPreResourceAllocation();

            // tbtp container
            TbtpCtrlMsg* firstTbtp = new TbtpCtrlMsg();
            firstTbtp->SetSfCounter(m_superframeCount%256);
            // firstTbtp->SetSfCounter(m_superframeCount);
            std::vector<TbtpCtrlMsg*> tbtps;
            tbtps.push_back(firstTbtp);

            Frame::UtAllocInfoContainer_t utAllocs; // <UT address, <rc0 val, rc1 val, ...>, bool>
            uint32_t maxMsgSizeInBytes = 100000;
            m_superframe->GenerateTimeSlots(tbtps,maxMsgSizeInBytes,utAllocs);

            UpdateDamaWithAlloc(utAllocs);

            double proc_time = Time::Now() - tbtp_proc_start_time;
            m_log->ClearOss(oss);
            oss << std::fixed << std::setprecision(5) << proc_time << "\n";
            m_log->WriteToFile(oss.str(),m_nccMac->GetLog()->GetFilePath(),"tbtp_proc_time");
            
            // send all TBTPs in tbtps
            m_log->WriteToFile("[Beam scheduler] Send TBTPs to NCC LLC !!\n");
            for (const auto& tbtp : tbtps)
            {
                m_netDev->SendControlMsg(m_gwSock,"0.0.0.0",tbtp); // sock = -2 => broadcast
                // m_nccMac->SendTbtpPktToGw(m_gwSock,"0.0.0.0",tbtp);
                TbtpSent(tbtp);

                double sfStartTime = m_superframeCount*m_superframe->GetSuperframeConf()->GetDuration();
                
                m_log->ClearOss(oss);
                oss << std::fixed << std::setprecision(5)
                    << "Time: " << Time::Print(Time::Now()) << ", Superframe index: " << m_superframeCount << ", Superframe count: " << tbtp->GetSfCounter() << ", Start time: " << Time::Print(sfStartTime) << ", TBTP processing time: " << proc_time << "\n";
                m_log->WriteToFile(oss.str(),m_log->GetFilePath(),m_log->GetFileName() + "_superframe_seq");

                std::map<std::string, uint32_t> utRcAlloc;
                for(auto tsConfsMap : tbtp->GetData()->TbtpMessage)
                {
                    auto utAddr = tsConfsMap.first;

                    if (utRcAlloc.find(utAddr) == utRcAlloc.end())
                    {
                        utRcAlloc[utAddr] = 0;
                    }

                    auto frameID = std::get<1>(tsConfsMap.second);
                    auto tsConfs = std::get<2>(tsConfsMap.second).second;  
                    for(auto tsConf : tsConfs)
                    {
                        uint8_t rcIdx = tsConf->GetRcIndex();
                        uint32_t wfID = tsConf->GetWaveFormId();
                        uint32_t tsBytes = m_superframe->GetSuperframeConf()->GetFrameConf(frameID)->GetWaveformConf()->GetWaveform(wfID)->GetPayloadInBytes();
                        utRcAlloc[utAddr] += tsBytes;
                    }
                }

                for(auto rcAlloc : utRcAlloc)
                {
                    double allocKbps = (rcAlloc.second*8)/m_superframe->GetSuperframeConf()->GetDuration()/1000;
                    
                    m_log->ClearOss(oss);
                    oss << std::fixed << std::setprecision(5) << Time::Now() << " " << allocKbps << "\n";
                    
                    std::string fileName = "UT_" + rcAlloc.first + "_tsAllocKbps";
                    m_log->WriteToFile(oss.str(),m_nccMac->GetLog()->GetFilePath(),fileName);
                }
            }
        }

        m_log->ClearOss(oss);
        oss << "[Beam scheduler] Scheduling spending time: " << (Time::Now() - tbtp_proc_start_time) << "\n";
        m_log->WriteToFile(oss.str());

        m_log->ClearOss(oss);
        uint64_t current_superframe_index = static_cast<uint64_t>(std::floor(Time::Now()/m_superframe->GetSuperframeConf()->GetDuration()));
        oss << "Scheduled superframe index: " << m_superframeCount << ", current superframe index: " << current_superframe_index << ", diff: " << (m_superframeCount - current_superframe_index) << "\n";
        m_log->WriteToFile(oss.str());
        
        m_log->ClearOss(oss);
        oss << "[Beam scheduler] Schedule complete (" << int(schedlCount) << ")\n";
        m_log->WriteToFile(oss.str());
        
        schedlCount++;
        m_superframeCount++;

        // std::thread genFigsThread(runPythonScript);
        // genFigsThread.join();

        next_schel_start_time += m_superframe->GetSuperframeConf()->GetDuration();
        double schel_start_d = next_schel_start_time - Time::Now();
        if(schel_start_d > 0)
            Time::Sleep(schel_start_d);
        else
            m_log->WriteToFile("Next scheduling start time outdate !!\n");
    }
}

void
BeamScheduler::DoPreResourceAllocation()
{
    if (!m_utInfos.empty())
    {
        std::ostringstream oss;

        m_log->WriteToFile("[Beam scheduler] Pre-allocation start !!\n");

        m_utRequestInfos.sort(CnoCompare(m_utInfos));
  
        Frame::FrameReqContainer_t allocReqs;
        for (UtReqInfoContainer_t::iterator it = m_utRequestInfos.begin(); it != m_utRequestInfos.end(); it++)
        {            
            allocReqs.push_back(&((*it)->second));
            
            // CNO statistic
            double utCno = m_utInfos[(*it)->first]->GetCnoEstimation();

            (*it)->second.m_cno = utCno;

            m_log->ClearOss(oss);
            oss << "[Beam scheduler] CNO: " << utCno << std::endl;
            m_log->WriteToFile(oss.str());
            
            if (std::isnan(utCno))
            {
                m_log->WriteToFile("CNO is NAN !!\n");
            }
            else
            {
                m_log->WriteToFile("CNO is not NAN !!\n");
                m_cnoSum = m_cnoSum + utCno;
                m_cnoCount++;
                m_avgCno = m_cnoSum/m_cnoCount;
            }

            // open the file and write value
            std::string fileName = "UT_" + (*it)->first.GetAddressVal() + "_cno";
            m_log->ClearOss(oss);
            oss << m_cnoSum << " " << m_cnoCount << " " << m_avgCno << std::endl;
            m_log->CleanAndWrite(oss.str(),m_log->GetFilePath(),fileName);
        }
        
        m_superframe->PreAllocateSymbols(allocReqs);

        m_log->WriteToFile("[Beam scheduler] Pre-allocation complete !!\n");
    }
    else
    {
        std::cout << "[Beam scheduler] No UT logon !!\n";
    }
}

void
BeamScheduler::SendCmtMessage(int sock, Address utAddr, double timeReceived)
{
    // Find the closest time slot to the pkt rev time from tbtp in m_tbtps
    double differenceClosest = 1000000;
    uint32_t tbtpIndexClosest = 0;
    uint32_t timeSlotIndexClosest = 0;
    
    for (auto pair : m_tbtps)
    {
        uint32_t sfCounter = pair.first;
        TbtpCtrlMsg* tbtp = pair.second;
        auto daTimeSlotsInfo = tbtp->GetDaTimeslots(utAddr.GetAddressVal());
        auto daTimeSlotsConf = std::get<2>(daTimeSlotsInfo).second;
        for (uint32_t i = 0; i < daTimeSlotsConf.size(); i++)
        {
            TimeSlotConf* tsConf = daTimeSlotsConf[i];
            if (tsConf->GetSlotType() == TimeSlotConf::SatTimeSlotType_t::SLOT_TYPE_TRC)
            {
                // superframe tx time
                double sfDuration = m_superframe->GetSuperframeConf()->GetDuration();
                double frameStartTime = sfCounter*sfDuration;

                double slotStartTime = tsConf->GetStartTime();
                
                uint8_t frameId = std::get<1>(daTimeSlotsInfo);
                double symbolRate = m_superframe->GetSuperframeConf()->GetFrameConf(frameId)->GetSymbolRateInBauds();
                double burstDuration = m_superframe->GetSuperframeConf()->GetFrameConf(frameId)->GetWaveformConf()->GetWaveform(tsConf->GetWaveFormId())->GetBurstDuration(symbolRate);
                
                double difference = timeReceived - frameStartTime - slotStartTime - burstDuration;

                if (std::fabs(difference) < differenceClosest)
                {
                    differenceClosest = std::fabs(difference);
                    timeSlotIndexClosest = i;
                    tbtpIndexClosest = sfCounter;
                }
            }
        }
    }

    // check the time correction (the time slot start time - rev time)
        // send logoff
        // send CMT

    if (tbtpIndexClosest == 0) return;

    auto it = m_tbtps.find(tbtpIndexClosest);
    auto daTimeSlotsInfo = it->second->GetDaTimeslots(utAddr.GetAddressVal());
    auto timeslots = std::get<2>(daTimeSlotsInfo).second;
    TimeSlotConf* tsConf = timeslots[timeSlotIndexClosest];

    if (tsConf->GetSlotType() == TimeSlotConf::SatTimeSlotType_t::SLOT_TYPE_TRC)
    {
        // superframe tx time
        double sfDuration = m_superframe->GetSuperframeConf()->GetDuration();
        double frameStartTime = it->second->GetSfCounter()*sfDuration;

        double slotStartTime = tsConf->GetStartTime();
        
        uint8_t frameId = std::get<1>(daTimeSlotsInfo);
        double symbolRate = m_superframe->GetSuperframeConf()->GetFrameConf(frameId)->GetSymbolRateInBauds();
        double burstDuration = m_superframe->GetSuperframeConf()->GetFrameConf(frameId)->GetWaveformConf()->GetWaveform(tsConf->GetWaveFormId())->GetBurstDuration(symbolRate);
        
        double difference =  frameStartTime + slotStartTime + burstDuration - timeReceived;

        double differenceNcr = difference*std::pow(10,6) * 27;

        if (differenceNcr > 16256000 || differenceNcr < -16256000)
        {
            std::ostringstream oss;
            oss << "[Beam scheduler] Burst Time Correction outside bounds, should be at least -16256 and at most 16256, but got " << differenceNcr << ". Forcing logoff of UT " << utAddr.GetAddressVal() << std::endl;
            m_log->WriteToFile(oss.str());

            // send logoff
            LogoffCtrlMsg* logoffMsg = new LogoffCtrlMsg();
            m_netDev->SendControlMsg(sock,utAddr.GetAddressVal(),logoffMsg);
            m_log->WriteToFile("[Beam scheduler] Send LOGOFF_RESPONSE_CTRL_MSG packet to " + utAddr.GetAddressVal() + " !!\n");
            // remove UT
            RemoveUt(utAddr);
            m_log->WriteToFile("[Beam scheduler] Send LOGOFF_RESPONSE_CTRL_MSG packet to " + utAddr.GetAddressVal() + ", and remove the UT information !!\n");
            std::cout << "[Beam scheduler] Send LOGOFF_RESPONSE_CTRL_MSG packet to " + utAddr.GetAddressVal() + ", and remove the UT information !!\n";
        }
        else
        {
            m_log->WriteToFile("[Beam scheduler] Send CMT_CTRL_MSG packet to LLC queue !!\n");
        }

        return;
    }
}

void
BeamScheduler::TbtpSent(TbtpCtrlMsg* tbtp)
{
    uint32_t superframeCounter = tbtp->GetSfCounter();
    m_tbtps.insert(std::make_pair(superframeCounter,tbtp));
}


}