#include "Includes.hpp"

#include "nccCore.hpp"
#include "beamScheduler.hpp"
#include "Dama.hpp"
#include "log.hpp"
#include "address.hpp"
#include "packet.hpp"

namespace tron
{

NccCore::NccCore()
{
    m_beamSchedulers.clear();
}

void 
NccCore::SetLog(LOG* log)
{
    m_log = log;
}

void
NccCore::AddUt(int sock, Address utAddr, int32_t satID, int32_t beamID, const DamaState* initState)
{
    auto key = std::make_tuple(satID, beamID);
    auto it = m_beamSchedulers.find(key);
    if (it != m_beamSchedulers.end())
    {
        it->second->AddUt(sock,utAddr,initState);
    }
    else
    {
        std::ostringstream oss;
        oss << "BeamScheduler not found for satellite " << satID << " beam " << beamID << ".\n";
        m_log->WriteToFile(oss.str());
    }
}

void 
NccCore::RemoveUt(Address utID, int32_t satID, int32_t beamID)
{
    auto key = std::make_tuple(satID, beamID);
    auto it = m_beamSchedulers.find(key);
    if (it != m_beamSchedulers.end())
    {
        it->second->RemoveUt(utID);
    }
    else
    {
        std::ostringstream oss;
        oss << "BeamScheduler not found for satellite " << satID << " beam " << beamID << ".\n";
        m_log->WriteToFile(oss.str());
    }
}

void 
NccCore::AddBeamScheduler(int32_t satID, int32_t beamID)
{
    auto key = std::make_tuple(satID, beamID);
    m_beamSchedulers[key] = std::make_unique<BeamScheduler>();
    
    std::ostringstream fp;
    fp << m_log->GetFilePath() + "Sat_" << satID <<"_beamScheduler_" << beamID << "/";
    LOG* beamSchedLOG = new LOG(fp.str(),"beamSchedLogFile");
    m_beamSchedulers[key]->SetLog(beamSchedLOG);
    
    m_log->WriteToFile("[NCC] Add beam scheduler success !!\n");
}

BeamScheduler* 
NccCore::GetBeamScheduler(int32_t satID, int32_t beamID)
{
    auto key = std::make_tuple(satID, beamID);
    auto it = m_beamSchedulers.find(key);
    if (it != m_beamSchedulers.end())
    {
        return it->second.get();
    }
    return nullptr;
}

void 
NccCore::SetAddress(Address addr)
{
    m_address = addr;
}

Address
NccCore::GetAddress()
{
    return m_address;
}

void
NccCore::UtCrReceived(Address utAddr, uint32_t satID, uint32_t beamID, Packet* pkt)
{
    GetBeamScheduler(satID,beamID)->UtCrReceived(utAddr,pkt);
}

void
NccCore::UtCnoUpdated(uint32_t satId,uint32_t beamId,Address sourceMac,double cno) // cno is determined by sinr
{
    m_beamSchedulers[std::make_pair(satId, beamId)]->UpdateUtCno(sourceMac,cno);
}

void 
NccCore::StartSchlTask(int32_t satID, int32_t beamID)
{
    auto key = std::make_tuple(satID, beamID);
    auto it = m_beamSchedulers.find(key);
    if (it != m_beamSchedulers.end())
    {
        it->second->StartSchedlThread(2.0);
    }
    else
    {
        std::ostringstream oss;
        oss << "BeamScheduler not found for satellite " << satID << " beam " << beamID << ".\n";
        m_log->WriteToFile(oss.str());
    }
}

}

