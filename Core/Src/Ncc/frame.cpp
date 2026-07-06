#include "Includes.hpp"

#include "frame.hpp"
#include "waveform.hpp"
#include "waveformconf.hpp"
#include "frameConf.hpp"
#include "log.hpp"
#include "address.hpp"
#include "controlMessage.hpp"

namespace tron
{

Frame::Frame(FrameConf* frameconf, uint32_t frameID):
    m_allocationDenied(true),
    m_maxCarrierCount(0),
    m_frameId(frameID),
    m_frameConf(frameconf)
{
    m_maxCarrierCount = m_frameConf->GetCarrierCount();
    m_waveformConf = m_frameConf->GetWaveformConf();
    m_guardTimeSymbols = m_frameConf->GetGuardTimeSymbols();
    m_maxSymbolsPerCarrier = frameconf->GetCarrierMaxSymbols();
    
    // Get the supported waveform burst length
    if (m_frameConf->GetWaveformConf()->IsAcmEnabled())
    {
        m_burstLenghts = m_frameConf->GetWaveformConf()->GetSupportedBurstLengths();
    }
    else
    {
        m_burstLenghts.push_back(m_waveformConf->GetDefaultBurstLength());
    }
    
    // Determine the most robust waveform
    uint32_t mostRobustWaveformId = 0;
    if (m_waveformConf->GetMostRobustWaveformId(mostRobustWaveformId,WaveformConf::SHORT_BURST_LENGTH))
    {
        m_mostRobustWaveform = m_waveformConf->GetWaveform(mostRobustWaveformId);
    }
    else
    {
        std::cout << "Most robust waveform not found, error in waveform configuration ???\n";
    }

    // Reset the allocation inform
    Reset();
}

void
Frame::Reset()
{    
    m_totalSymbolsInFrame = m_maxSymbolsPerCarrier * m_maxCarrierCount;
    m_preAllocatedCraSymbols = 0;
    m_preAllocatedMinRdbcSymbols = 0;
    m_preAllocatedRdbcSymbols = 0;
    m_preAllocatedVdbcSymbols = 0;

    m_utAllocs.clear();
    m_rcAllocs.clear();

    m_allocationDenied = false;
}

uint32_t
Frame::GetCarrierMinPayloadInBytes() const
{
    return m_frameConf->GetCarrierMinPayloadInBytes();
}

Waveform*
Frame::GetMostRobustWaveform() const
{
    return m_mostRobustWaveform;
}

uint16_t
Frame::GetCarrierCount() const
{
    return m_maxCarrierCount;
}

double
Frame::GetCarrierBandwidthHz(bool checkParent) const
{
    // if (checkParent && m_frameConf->IsSubdivided())
    //     return 0.0;
    return m_frameConf->GetCarrierBandwidthHz();
}

double
Frame::GetCcLoad(CcLevel_t ccLevel)
{
    double load = NAN;

    switch (ccLevel)
    {
    case CC_LEVEL_CRA:
        load = m_preAllocatedCraSymbols - m_totalSymbolsInFrame;
        break;

    case CC_LEVEL_CRA_MIN_RBDC:
        load = (m_preAllocatedCraSymbols + m_preAllocatedMinRdbcSymbols) - m_totalSymbolsInFrame;
        break;

    case CC_LEVEL_CRA_RBDC:
        load = (m_preAllocatedCraSymbols + m_preAllocatedRdbcSymbols) - m_totalSymbolsInFrame;
        break;

    case CC_LEVEL_CRA_RBDC_VBDC:
        load = (m_preAllocatedCraSymbols + m_preAllocatedRdbcSymbols + m_preAllocatedVdbcSymbols) - m_totalSymbolsInFrame;
        break;

    default:
        std::cout << "[Error] Not supported CC level!!!\n";
        break;
    }

    return load;
}

std::string
Frame::GetCclevelName(CcLevel_t ccLevel)
{
    std::string name;
    switch (ccLevel)
    {
    case CC_LEVEL_CRA:
        name = "CC_LEVEL_CRA";
        break;

    case CC_LEVEL_CRA_MIN_RBDC:
        name = "CC_LEVEL_CRA_MIN_RBDC";
        break;

    case CC_LEVEL_CRA_RBDC:
        name = "CC_LEVEL_CRA_RBDC";
        break;

    case CC_LEVEL_CRA_RBDC_VBDC:
        name = "CC_LEVEL_CRA_RBDC_VBDC";
        break;

    default:
        std::cout << "[Error] Not supported CC level!!!\n";
        break;
    }

    return name;
}

bool
Frame::Allocate(CcLevel_t ccLevel, FrameReq* frameReq, uint32_t wfID)
{    
    bool allocated = false;

    if (!m_allocationDenied)
    {        
        // convert request in bytes to symbols based on given waveform
        Frame::FrameInfo reqInSymbols = FrameInfo(frameReq->m_reqPerRc, m_waveformConf->GetWaveform(wfID), frameReq->m_generateCtrlSlot, m_mostRobustWaveform->GetBurstLengthInSymbols());
        m_usedwfid = wfID;
        
        if (reqInSymbols.m_minRbdcSymbols > reqInSymbols.m_rbdcSymbols)
        {
            std::cout << "[Error] Min RBDC bytes is greater than RBDC bytes !!!\n";
        }

        std::ostringstream oss;

        std::string fileName = "UT_" + frameReq->m_address.GetAddressVal()+ "_reqPerRC";
        for (auto rcReq : reqInSymbols.m_allocInfoPerRc)
        {
            m_log->ClearOss(oss);
            oss << rcReq.m_craSymbols << " " << rcReq.m_minRbdcSymbols << " " << rcReq.m_rbdcSymbols << " " << rcReq.m_vbdcSymbols << " " << m_maxSymbolsPerCarrier << std::endl;
            m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName);
        }
        
        // ccLevel allocation informatiom
        std::string fileName1 = "Frame_" + std::to_string(m_frameId) + "_ccLevel";
        // std::ofstream outFile(m_log->GetFilePath() + fileName, std::ios::trunc);
        m_log->ClearOss(oss);
        oss << 
        GetCclevelName(ccLevel) << 
        " " << frameReq->m_address.GetAddressVal() <<
        " " << reqInSymbols.m_craSymbols << 
        " " << reqInSymbols.m_minRbdcSymbols << 
        " " << reqInSymbols.m_rbdcSymbols << 
        " " << reqInSymbols.m_vbdcSymbols <<
        " " << m_preAllocatedCraSymbols << 
        " " << m_preAllocatedMinRdbcSymbols << 
        " " << m_preAllocatedRdbcSymbols << 
        " " << m_preAllocatedVdbcSymbols << 
        " " << m_maxSymbolsPerCarrier <<
        " " << m_totalSymbolsInFrame << std::endl;
        m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName1);
     
        m_log->ClearOss(oss);
        oss << "  Total symbols in frame: " << m_totalSymbolsInFrame << ", Symbols per carrier: " << m_maxSymbolsPerCarrier << "\n";
        m_log->WriteToFile(oss.str());
            
        m_log->ClearOss(oss);
        oss << "  Pre-allocation in frame, CRA: " << m_preAllocatedCraSymbols << ", MinRBDC: " << m_preAllocatedMinRdbcSymbols << ", RBDC: " << m_preAllocatedRdbcSymbols << ", VBDC: " << m_preAllocatedVdbcSymbols << " (symbols)\n";
        m_log->WriteToFile(oss.str());
        
        // RC request
        m_log->WriteToFile("  UT request:\n");
        for(uint32_t i = 0; i < reqInSymbols.m_allocInfoPerRc.size(); i++)
        {
            auto rc = reqInSymbols.m_allocInfoPerRc[i];
            m_log->ClearOss(oss);
            oss << "   " << " RC: " << i << " CRA: " << rc.m_craSymbols << " MinRBDC: " << rc.m_minRbdcSymbols << " RBDC: " << rc.m_rbdcSymbols << " VBDC: " << rc.m_vbdcSymbols << std::endl;
            m_log->WriteToFile(oss.str());
        }
         
        m_log->ClearOss(oss);
        oss << "   Total request, CRA: " << reqInSymbols.m_craSymbols << ", MinRBDC: " << reqInSymbols.m_minRbdcSymbols << ", RBDC: " << reqInSymbols.m_rbdcSymbols << ", VBDC: " << reqInSymbols.m_vbdcSymbols << " (symbols)\n";
        m_log->WriteToFile(oss.str());    
        
        m_log->ClearOss(oss);
        oss << "  " << GetCclevelName(ccLevel) << std::endl;
        m_log->WriteToFile(oss.str());

        double symbolsLeftInFrame;
        switch (ccLevel)
        {
            case CC_LEVEL_CRA:
            {
                m_preAllocatedCraSymbols += reqInSymbols.m_craSymbols;

                symbolsLeftInFrame = m_totalSymbolsInFrame - m_preAllocatedCraSymbols;
                double symbolsToUse = std::min<double>(symbolsLeftInFrame, m_maxSymbolsPerCarrier);
                
                m_log->ClearOss(oss);
                oss << "    Remaining symbols in frame: " << symbolsLeftInFrame << ", Symbols per carrier: " << m_maxSymbolsPerCarrier << ", Available symbols for UT: " << symbolsToUse << std::endl;
                m_log->WriteToFile(oss.str());
                
                if ((reqInSymbols.m_craSymbols) <= m_maxSymbolsPerCarrier)
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols << " are less than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                    
                    double symbolsLeftInCarrier = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols; // remaining symbols in carrier.

                    m_preAllocatedMinRdbcSymbols += std::min<double>(reqInSymbols.m_minRbdcSymbols, symbolsLeftInCarrier);
                    
                    m_preAllocatedRdbcSymbols += std::min<double>(reqInSymbols.m_rbdcSymbols, symbolsLeftInCarrier);

                    m_log->ClearOss(oss);
                    oss << "    Pre-allocation symbols for UT in frame: CRA: " << reqInSymbols.m_craSymbols
                        << ", MinRBDC: " << std::min<double>(reqInSymbols.m_minRbdcSymbols, symbolsLeftInCarrier)
                        << ", RBDC: " << std::min<double>(reqInSymbols.m_rbdcSymbols, symbolsLeftInCarrier);

                    if (m_maxSymbolsPerCarrier >= (reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols)) // carrier has the symbols after (cra + rbdc) are allocated.
                    {
                        double vbdcSymbolsInCarrier = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_rbdcSymbols; // the symbols vbdc can be allocated.
                        m_preAllocatedVdbcSymbols += std::min<double>(reqInSymbols.m_vbdcSymbols, vbdcSymbolsInCarrier);

                        oss << ", VBDC: " << std::min<double>(reqInSymbols.m_vbdcSymbols, vbdcSymbolsInCarrier);
                    }
                    oss << std::endl;
                    m_log->WriteToFile(oss.str());

                    allocated = true;
                }
                else
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols << " are greater than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                }

                allocated = true; 
            }
            break;

            case CC_LEVEL_CRA_MIN_RBDC:
            {
                symbolsLeftInFrame = m_totalSymbolsInFrame - m_preAllocatedCraSymbols - m_preAllocatedMinRdbcSymbols;
                double symbolsToUse = std::min<double>(symbolsLeftInFrame, m_maxSymbolsPerCarrier); // we restrict the UT request (cra + rbdc + vbdc) can only transmit by one carrier

                m_log->ClearOss(oss);
                oss << "    Remaining symbols in frame: " << symbolsLeftInFrame << ", Symbols per carrier: " << m_maxSymbolsPerCarrier << ", Available symbols for UT: " << symbolsToUse << std::endl;
                m_log->WriteToFile(oss.str());
                
                if (symbolsToUse >= (reqInSymbols.m_craSymbols + reqInSymbols.m_minRbdcSymbols))
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols + reqInSymbols.m_minRbdcSymbols << " are less than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                    
                    m_preAllocatedCraSymbols += reqInSymbols.m_craSymbols;
                    m_preAllocatedMinRdbcSymbols += reqInSymbols.m_minRbdcSymbols;

                    double symbolsLeftInCarrier = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_minRbdcSymbols;
                    
                    m_preAllocatedRdbcSymbols += std::min<double>(reqInSymbols.m_rbdcSymbols, symbolsLeftInCarrier + reqInSymbols.m_minRbdcSymbols);

                    m_log->ClearOss(oss);
                    oss << "    Pre-allocation symbols for UT in frame: CRA: " << reqInSymbols.m_craSymbols 
                        << ", MinRBDC: " << reqInSymbols.m_minRbdcSymbols 
                        << ", RBDC: " << std::min<double>(reqInSymbols.m_rbdcSymbols, symbolsLeftInCarrier + reqInSymbols.m_minRbdcSymbols);
                    
                    if (symbolsToUse >= (reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols))
                    {
                        double vbdcSymbolsInCarrier = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_rbdcSymbols;
                        m_preAllocatedVdbcSymbols += std::min<double>(reqInSymbols.m_vbdcSymbols, vbdcSymbolsInCarrier);
                        
                        oss << ", VBDC: " << std::min<double>(reqInSymbols.m_vbdcSymbols, vbdcSymbolsInCarrier);
                    }
                    oss << std::endl;
                    m_log->WriteToFile(oss.str());

                    allocated = true;
                }
                else
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols + reqInSymbols.m_minRbdcSymbols << " are greater than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                }
            }
            break;

            case CC_LEVEL_CRA_RBDC:
            {
                symbolsLeftInFrame = m_totalSymbolsInFrame - m_preAllocatedCraSymbols - m_preAllocatedRdbcSymbols;
                double symbolsToUse = std::min<double>(symbolsLeftInFrame, m_maxSymbolsPerCarrier);

                m_log->ClearOss(oss);
                oss << "    Remaining symbols in frame: " << symbolsLeftInFrame << ", Symbols per carrier: " << m_maxSymbolsPerCarrier << ", Available symbols for UT: " << symbolsToUse << std::endl;
                m_log->WriteToFile(oss.str());
                
                if (symbolsToUse >= (reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols))
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols << " are less than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                    
                    double symbolsLeftInCarrier = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_rbdcSymbols;

                    m_preAllocatedCraSymbols += reqInSymbols.m_craSymbols;
                    m_preAllocatedMinRdbcSymbols += reqInSymbols.m_minRbdcSymbols;
                    m_preAllocatedRdbcSymbols += reqInSymbols.m_rbdcSymbols;
                    m_preAllocatedVdbcSymbols += std::min<double>(reqInSymbols.m_vbdcSymbols, symbolsLeftInCarrier);

                    m_log->ClearOss(oss);
                    oss << "    Pre-allocation symbols for UT in frame: CRA: " << reqInSymbols.m_craSymbols 
                        << ", MinRBDC: " << reqInSymbols.m_minRbdcSymbols 
                        << ", RBDC: " << reqInSymbols.m_rbdcSymbols
                        << ", VBDC: " << std::min<double>(reqInSymbols.m_vbdcSymbols, symbolsLeftInCarrier)
                        << std::endl;
                    m_log->WriteToFile(oss.str());

                    allocated = true;
                }
                else
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols << " are greater than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                }
            }
            break;

            case CC_LEVEL_CRA_RBDC_VBDC:
            {
                symbolsLeftInFrame = m_totalSymbolsInFrame - m_preAllocatedCraSymbols - m_preAllocatedRdbcSymbols - m_preAllocatedVdbcSymbols;
                double symbolsToUse = std::min<double>(symbolsLeftInFrame, m_maxSymbolsPerCarrier);

                m_log->ClearOss(oss);
                oss << "    Remaining symbols in frame: " << symbolsLeftInFrame << ", Symbols per carrier: " << m_maxSymbolsPerCarrier << ", Available symbols for UT: " << symbolsToUse << std::endl;
                m_log->WriteToFile(oss.str());
                
                if (symbolsToUse >= (reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols + reqInSymbols.m_vbdcSymbols))
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols + reqInSymbols.m_vbdcSymbols << " are less than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                    
                    m_preAllocatedCraSymbols += reqInSymbols.m_craSymbols;
                    m_preAllocatedMinRdbcSymbols += reqInSymbols.m_minRbdcSymbols;
                    m_preAllocatedRdbcSymbols += reqInSymbols.m_rbdcSymbols;
                    m_preAllocatedVdbcSymbols += reqInSymbols.m_vbdcSymbols;

                    m_log->ClearOss(oss);
                    oss << "    Pre-allocation symbols for UT in frame: CRA: " << reqInSymbols.m_craSymbols 
                        << ", MinRBDC: " << reqInSymbols.m_minRbdcSymbols 
                        << ", RBDC: " << reqInSymbols.m_rbdcSymbols
                        << ", VBDC: " << reqInSymbols.m_vbdcSymbols
                        << std::endl;
                    m_log->WriteToFile(oss.str());

                    allocated = true;
                }
                else
                {
                    m_log->ClearOss(oss);
                    oss << "    Symbols need to be allocated: " << reqInSymbols.m_craSymbols + reqInSymbols.m_rbdcSymbols + reqInSymbols.m_vbdcSymbols << " are greater than available symbols.\n";
                    m_log->WriteToFile(oss.str());
                }
            }
            break;

            default:
                std::cout << "[Error] Not supported CC level !!!\n";
            break;
        }

        if (allocated)
        {           
            m_utReqBytes.push_back(frameReq);

            // update request according to carrier limit and store allocation request
            UpdateAndStoreAllocReq(frameReq->m_address, frameReq->m_cno, reqInSymbols);
            
            m_log->ClearOss(oss);
            oss << "  Pre-allocation in frame: CRA: " << m_preAllocatedCraSymbols << ", MinRBDC: " << m_preAllocatedMinRdbcSymbols << ", RBDC: " << m_preAllocatedRdbcSymbols << ", VBDC: " << m_preAllocatedVdbcSymbols << " (symbols)\n";
            m_log->WriteToFile(oss.str());

            // frame pre-allocation information
            std::string fileName1 = "Frame_" + std::to_string(m_frameId) + "_PreAlloc";
            m_log->ClearOss(oss);
            oss << m_preAllocatedCraSymbols << " " << m_preAllocatedRdbcSymbols << " " << m_preAllocatedVdbcSymbols << " " << m_preAllocatedMinRdbcSymbols << " " << m_totalSymbolsInFrame << std::endl;
            m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName1);
        }
        else
        {
            m_log->WriteToFile("    Go to next ccLevel !!\n");
        }

    }

    return allocated;
}

Frame::FrameInfo::FrameInfo():
m_ctrlSlotPresent(false),
m_craSymbols(0.0),
m_minRbdcSymbols(0.0),
m_rbdcSymbols(0.0),
m_vbdcSymbols(0.0)
{};

Frame::FrameInfo::FrameInfo(uint8_t countOfRcs):
m_ctrlSlotPresent(false),
m_craSymbols(0.0),
m_minRbdcSymbols(0.0),
m_rbdcSymbols(0.0),
m_vbdcSymbols(0.0)
{
    m_allocInfoPerRc = FrameInfoReqItemContainer_t(countOfRcs, FrameInfoReqItem());
};

Frame::FrameInfo::FrameInfo(FrameReqItemContainer_t& req, Waveform* trcWaveForm, bool ctrlSlotPresent, double ctrlSlotLength):
    m_ctrlSlotPresent(ctrlSlotPresent),
    m_craSymbols(0.0),
    m_minRbdcSymbols(0.0),
    m_rbdcSymbols(0.0),
    m_vbdcSymbols(0.0)
{
    for (FrameReqItemContainer_t::const_iterator it = req.begin(); it != req.end(); it++)
    {
        FrameInfoReqItem reqInSymbols;

        reqInSymbols.m_craSymbols = trcWaveForm->GetBurstLengthInSymbols() * it->m_craBytes / trcWaveForm->GetPayloadInBytes();
        reqInSymbols.m_minRbdcSymbols = trcWaveForm->GetBurstLengthInSymbols() * it->m_minRbdcBytes / trcWaveForm->GetPayloadInBytes();
        reqInSymbols.m_rbdcSymbols = trcWaveForm->GetBurstLengthInSymbols() * it->m_rbdcBytes / trcWaveForm->GetPayloadInBytes();
        reqInSymbols.m_vbdcSymbols = trcWaveForm->GetBurstLengthInSymbols() * it->m_vbdcBytes / trcWaveForm->GetPayloadInBytes();

        // if control slot should be allocated and RC index is 0
        // add symbols needed for control slot to CRA symbols
        if (m_ctrlSlotPresent && (it == req.begin()))
        {
            reqInSymbols.m_craSymbols += ctrlSlotLength;
        }

        m_craSymbols += reqInSymbols.m_craSymbols;
        m_minRbdcSymbols += reqInSymbols.m_minRbdcSymbols;
        m_rbdcSymbols += reqInSymbols.m_rbdcSymbols;
        m_vbdcSymbols += reqInSymbols.m_vbdcSymbols;

        m_allocInfoPerRc.push_back(reqInSymbols);
    }
}

void
Frame::UpdateAndStoreAllocReq(Address utAddr, double cno, FrameInfo& reqInSymbols)
{    
    // add request and empty allocation info container
    FrameUTInfo utAlloc;
    utAlloc.m_original_req = reqInSymbols;

    std::ostringstream oss;
    
    if ((m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols) < 0)
    {
        m_log->ClearOss(oss);
        oss << "[Error] CRA symbols: " << reqInSymbols.m_craSymbols << " are greater than available symbols in frame: " << m_maxSymbolsPerCarrier << ", does not fit in to carrier. Error in configuration or CAC ?\n";
        std::cout << oss.str();
        m_log->WriteToFile(oss.str());
    }
    else if ((m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_minRbdcSymbols) < 0)
    {
        double minRbdcSymbolsLeft = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols;

        // share symbols left between minimum RBDC requests in RCs in relation of the request
        for (FrameInfoReqItemContainer_t::iterator it = reqInSymbols.m_allocInfoPerRc.begin(); it != reqInSymbols.m_allocInfoPerRc.end(); it++)
        {
            it->m_vbdcSymbols = 0.0;
            it->m_minRbdcSymbols = (it->m_minRbdcSymbols / reqInSymbols.m_minRbdcSymbols) * minRbdcSymbolsLeft;
            it->m_rbdcSymbols = it->m_minRbdcSymbols;
        }

        // update UT total request
        reqInSymbols.m_minRbdcSymbols = minRbdcSymbolsLeft;
        reqInSymbols.m_rbdcSymbols = minRbdcSymbolsLeft;
        reqInSymbols.m_vbdcSymbols = 0;
    }
    else if ((m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_rbdcSymbols) < 0)
    {
        double rbdcSymbolsLeft = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_minRbdcSymbols;
        double rbdcReqOverMinRbdc = reqInSymbols.m_rbdcSymbols - reqInSymbols.m_minRbdcSymbols;

        if (rbdcReqOverMinRbdc > 0)
        {
            // share symbols left over minimum RBDC between RBDC requests in RCs in relation of the request
            for (FrameInfoReqItemContainer_t::iterator it = reqInSymbols.m_allocInfoPerRc.begin(); it != reqInSymbols.m_allocInfoPerRc.end(); it++)
            {
                it->m_vbdcSymbols = 0.0;
                double rcRbdcReqOverMinRbdc = std::max(0.0, (it->m_rbdcSymbols - it->m_minRbdcSymbols));

                it->m_rbdcSymbols = ((rcRbdcReqOverMinRbdc / rbdcReqOverMinRbdc) * rbdcSymbolsLeft) + it->m_minRbdcSymbols;
            }
        }

        // update UT total request
        reqInSymbols.m_rbdcSymbols = rbdcSymbolsLeft + reqInSymbols.m_minRbdcSymbols;
        reqInSymbols.m_vbdcSymbols = 0;
    }
    else if ((m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_rbdcSymbols - reqInSymbols.m_vbdcSymbols) < 0)
    {
        double vbdcSymbolsLeft = m_maxSymbolsPerCarrier - reqInSymbols.m_craSymbols - reqInSymbols.m_rbdcSymbols;

        // share symbols left over RBDC between VBDC requests in RCs in relation of the request
        for (FrameInfoReqItemContainer_t::iterator it = reqInSymbols.m_allocInfoPerRc.begin(); it != reqInSymbols.m_allocInfoPerRc.end(); it++)
        {
            it->m_vbdcSymbols = (it->m_vbdcSymbols / reqInSymbols.m_vbdcSymbols) * vbdcSymbolsLeft;
        }

        reqInSymbols.m_vbdcSymbols = vbdcSymbolsLeft;
    }

    utAlloc.m_request = reqInSymbols;
    utAlloc.m_allocation = FrameInfo(reqInSymbols.m_allocInfoPerRc.size());
    utAlloc.m_cno = cno;
    utAlloc.m_usedwfid = m_usedwfid;

    for (uint8_t i = 0; i < reqInSymbols.m_allocInfoPerRc.size(); i++)
    {
        RcAllocItem_t rcAlloc = std::make_pair(utAddr, i);
        m_rcAllocs.push_back(rcAlloc);
    }

    m_utAllocs.insert(std::make_pair(utAddr, utAlloc));

    int rc_count = 0;
    m_log->WriteToFile("    UT request update:\n");
    for (FrameInfoReqItemContainer_t::iterator it = reqInSymbols.m_allocInfoPerRc.begin(); it != reqInSymbols.m_allocInfoPerRc.end(); it++)
    {
        m_log->ClearOss(oss);
        oss << "     Request class: " << rc_count << " :"
            << ", CRA: " << it->m_craSymbols
            << ", MinRBDC: " << it->m_minRbdcSymbols
            << ", RBDC: " << it->m_rbdcSymbols
            << ", VBDC: " << it->m_vbdcSymbols << std::endl;
        m_log->WriteToFile(oss.str());
        rc_count++;
    }
    
    m_log->ClearOss(oss);
    oss << "     Total request, "
        << "CRA: " << reqInSymbols.m_craSymbols
        << ", MinRBDC: " << reqInSymbols.m_minRbdcSymbols
        << ", RBDC: " << reqInSymbols.m_rbdcSymbols
        << ", VBDC: " << reqInSymbols.m_vbdcSymbols << std::endl;
    m_log->WriteToFile(oss.str());
}

void
Frame::PreAllocateSymbols(double targetLoad, bool fcaEnable)
{
    if (!m_allocationDenied)
    {
        if ((targetLoad >= 0) && (targetLoad <= 1))
        {
            m_availableSymbolsInFrame = targetLoad * m_totalSymbolsInFrame;
            ShareSymbols(fcaEnable);

            std::ostringstream oss;
            m_log->WriteToFile("   Pre-allocation result:\n");
            for (UtAllocContainer_t::iterator utAllo = m_utAllocs.begin(); utAllo != m_utAllocs.end(); ++utAllo)
            {
                uint32_t preAlloc = 0;
                
                Address utAddr = utAllo->first;

                std::string fileName1 = "UT_" + utAddr.GetAddressVal() + "_updatedReqPerRC";

                std::string fileName2 = "UT_" + utAddr.GetAddressVal() + "_preAllocPerRC";

                // per RC
                for (uint32_t i = 0; i < utAllo->second.m_allocation.m_allocInfoPerRc.size(); i++)
                {
                    double wfLen = m_waveformConf->GetWaveform(m_usedwfid)->GetBurstLengthInSymbols();
                    uint32_t wfBytes = m_waveformConf->GetWaveform(m_usedwfid)->GetPayloadInBytes();
                    double bytes_symbols = wfBytes/wfLen;
                    
                    double cra_alloc_symbols = utAllo->second.m_allocation.m_allocInfoPerRc[i].m_craSymbols;
                    double minRbdc_alloc_symbols = utAllo->second.m_allocation.m_allocInfoPerRc[i].m_minRbdcSymbols;
                    double rbdc_alloc_symbols = utAllo->second.m_allocation.m_allocInfoPerRc[i].m_rbdcSymbols;
                    double vbdc_alloc_symbols = utAllo->second.m_allocation.m_allocInfoPerRc[i].m_vbdcSymbols;

                    preAlloc += cra_alloc_symbols + rbdc_alloc_symbols + vbdc_alloc_symbols;
                    
                    m_log->ClearOss(oss);
                    oss << "    " << utAddr.GetAddressVal() << " RC: " << i << " CRA: " << cra_alloc_symbols << " MinRBDC: " << minRbdc_alloc_symbols << " RBDC: " << rbdc_alloc_symbols << " VBDC: " << vbdc_alloc_symbols << std::endl;
                    m_log->WriteToFile(oss.str());

                    m_log->ClearOss(oss);
                    oss << utAllo->second.m_request.m_allocInfoPerRc[i].m_craSymbols << " "
                        << utAllo->second.m_request.m_allocInfoPerRc[i].m_minRbdcSymbols << " "
                        << utAllo->second.m_request.m_allocInfoPerRc[i].m_rbdcSymbols << " "
                        << utAllo->second.m_request.m_allocInfoPerRc[i].m_vbdcSymbols << " "
                        << m_maxSymbolsPerCarrier << std::endl;
                    m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName1);
                    
                    m_log->ClearOss(oss);
                    oss << cra_alloc_symbols << " " << minRbdc_alloc_symbols << " " << rbdc_alloc_symbols << " " << vbdc_alloc_symbols << " " << m_maxSymbolsPerCarrier << std::endl;
                    m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName2);
                }

                m_log->ClearOss(oss);
                oss << "    " << "Total symbols pre-allocation: " << preAlloc << "\n";
                m_log->WriteToFile(oss.str());
            }

            m_log->WriteToFile("Share the frame remaining symbols is completed !!\n");
        }
        else
        {
            std::cout << "target load must be between 0 and 1.\n";
        }

        m_allocationDenied = true;
    }
}

void
Frame::ShareSymbols(bool fcaEnabled)
{
    std::string fileName2 = "Frame_" + std::to_string(m_frameId) + "_sharingSymbols";

    std::ostringstream oss;
    
    if ((m_preAllocatedCraSymbols + m_preAllocatedRdbcSymbols + m_preAllocatedVdbcSymbols) <= m_availableSymbolsInFrame)
    {
        AcceptRequests(CC_LEVEL_CRA_RBDC_VBDC);

        m_log->WriteToFile("Share the frame remaining symbols in CC_LEVEL_CRA_RBDC_VBDC !!\n");
        m_log->WriteToFile("   Share the frame remaining for UTs VBDC !!\n");

        if (fcaEnabled)
        {
            // share additional VBDC resources

            // calculate how many symbols left over
            double vbdcSymbolsLeft = m_availableSymbolsInFrame - m_preAllocatedCraSymbols - m_preAllocatedRdbcSymbols - m_preAllocatedVdbcSymbols;
            // m_preAllocatedVdbcSymbols += vbdcSymbolsLeft;

            // sort RCs according to VBDC requests
            CcReqCompare vbdcCompare = CcReqCompare(m_utAllocs, CcReqCompare::CC_TYPE_VBDC);
            m_rcAllocs.sort(vbdcCompare);

            uint32_t rcAllocsLeft = m_rcAllocs.size();

            // do share by adding a share to all RC/VBDC allocations
            for (RcAllocContainer_t::iterator it = m_rcAllocs.begin(); it != m_rcAllocs.end() && (vbdcSymbolsLeft > 0); it++)
            {
                double freeUtSymbols = std::max<double>(0.0, m_maxSymbolsPerCarrier - m_utAllocs.at(it->first).m_allocation.GetTotalSymbols()); // Available symbols for UT, can not more than carrier symbols.
                double symbolsToAdd = std::min<double>(freeUtSymbols, (vbdcSymbolsLeft / rcAllocsLeft)); // Symbols assigned to UT. (vbdcSymbolsLeft / rcAllocsLeft) is the symbols want to assign to UT

                // only share symbols to RCs requested RBDC or VBDC
                if ((m_utAllocs.at(it->first).m_request.m_allocInfoPerRc[it->second].m_rbdcSymbols >0) || (m_utAllocs.at(it->first).m_request.m_allocInfoPerRc[it->second].m_vbdcSymbols > 0))
                {
                    m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_vbdcSymbols += symbolsToAdd;
                    m_utAllocs.at(it->first).m_allocation.m_vbdcSymbols += symbolsToAdd;
                    vbdcSymbolsLeft -= symbolsToAdd;

                    m_preAllocatedVdbcSymbols += symbolsToAdd;

                    m_log->ClearOss(oss);
                    oss << it->first.GetAddressVal() << " " << int(it->second) << " " << "vbdc" << " " << symbolsToAdd << std::endl;
                    m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName2);

                    m_log->ClearOss(oss);
                    oss << "    " << it->first.GetAddressVal() << " RC: " << int(it->second) << " " << "vbdc" << " " << symbolsToAdd << std::endl;
                    m_log->WriteToFile(oss.str());
                }
                rcAllocsLeft--;
            }
        }
    }
    else if ((m_preAllocatedCraSymbols + m_preAllocatedRdbcSymbols) <= m_availableSymbolsInFrame)
    {
        // share VBDC resources

        // calculate how many symbols left over
        double vbdcSymbolsLeft = m_availableSymbolsInFrame - m_preAllocatedCraSymbols - m_preAllocatedRdbcSymbols;
        // m_preAllocatedVdbcSymbols = vbdcSymbolsLeft;
        m_preAllocatedVdbcSymbols = 0;

        // sort RCs according to VBDC requests
        CcReqCompare vbdcCompare = CcReqCompare(m_utAllocs, CcReqCompare::CC_TYPE_VBDC);
        m_rcAllocs.sort(vbdcCompare);

        AcceptRequests(CC_LEVEL_CRA_RBDC);

        m_log->WriteToFile("Share the frame remaining symbols in CC_LEVEL_CRA_RBDC !!\n");

        uint32_t rcAllocsLeft = m_rcAllocs.size();

        // do share by setting a share to all RC/VBDC allocations
        for (RcAllocContainer_t::iterator it = m_rcAllocs.begin(); it != m_rcAllocs.end() && (vbdcSymbolsLeft > 0); it++)
        {
            double freeUtSymbols = std::max<double>(0.0, m_maxSymbolsPerCarrier - m_utAllocs.at(it->first).m_allocation.GetTotalSymbols());
            double symbolsToAdd = std::min<double>(freeUtSymbols, (vbdcSymbolsLeft / rcAllocsLeft));

            // only share symbols to RCs requested VBDC
            if (m_utAllocs.at(it->first).m_request.m_allocInfoPerRc[it->second].m_vbdcSymbols > 0)
            {
                m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_vbdcSymbols = symbolsToAdd;
                m_utAllocs.at(it->first).m_allocation.m_vbdcSymbols += symbolsToAdd;
                vbdcSymbolsLeft -= symbolsToAdd;

                m_preAllocatedVdbcSymbols += symbolsToAdd;

                m_log->ClearOss(oss);
                oss << it->first.GetAddressVal() << " " << int(it->second) << " " << "vbdc" << " " << symbolsToAdd << std::endl;
                m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName2);
                
                m_log->ClearOss(oss);
                oss << "    " << it->first.GetAddressVal() << " RC: " << int(it->second) << " " << "vbdc" << " " << symbolsToAdd << std::endl;
                m_log->WriteToFile(oss.str());
            }
            rcAllocsLeft--;
        }
    }
    else if ((m_preAllocatedCraSymbols + m_preAllocatedMinRdbcSymbols) <= m_availableSymbolsInFrame)
    {
        // share RBDC resources

        // calculate how many symbols left over
        double rbdcSymbolsLeft = m_availableSymbolsInFrame - m_preAllocatedCraSymbols - m_preAllocatedMinRdbcSymbols;

        m_preAllocatedVdbcSymbols = 0;
        // m_preAllocatedRdbcSymbols = rbdcSymbolsLeft + m_preAllocatedMinRdbcSymbols; // maybe need to add m_preAllocatedMinRdbcSymbols
        m_preAllocatedRdbcSymbols = 0;

        // sort RCs according to RBDC requests
        CcReqCompare rbdcCompare = CcReqCompare(m_utAllocs, CcReqCompare::CC_TYPE_RBDC);
        m_rcAllocs.sort(rbdcCompare);

        AcceptRequests(CC_LEVEL_CRA_MIN_RBDC);

        m_log->WriteToFile("Share the frame remaining symbols in CC_LEVEL_CRA_MIN_RBDC !!\n");

        uint32_t rcAllocsLeft = m_rcAllocs.size();

        // do share by setting a share to all RC/RBDC allocations
        for (RcAllocContainer_t::iterator it = m_rcAllocs.begin(); it != m_rcAllocs.end() && (rbdcSymbolsLeft > 0); it++)
        {
            double freeUtSymbols = std::max<double>(0.0, m_maxSymbolsPerCarrier - m_utAllocs.at(it->first).m_allocation.GetTotalSymbols());
            double symbolsToAdd = std::min<double>(freeUtSymbols, (rbdcSymbolsLeft / rcAllocsLeft));

            // only share symbols to RCs requested RBDC
            if (m_utAllocs.at(it->first).m_request.m_allocInfoPerRc[it->second].m_rbdcSymbols > 0)
            {
                m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_rbdcSymbols = symbolsToAdd + m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_minRbdcSymbols;
                m_utAllocs.at(it->first).m_allocation.m_rbdcSymbols += symbolsToAdd + m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_minRbdcSymbols;
                rbdcSymbolsLeft -= symbolsToAdd;

                m_preAllocatedRdbcSymbols += symbolsToAdd + m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_minRbdcSymbols;

                m_log->ClearOss(oss);
                oss << it->first.GetAddressVal() << " " << int(it->second) << " " << "rbdc" << " " << symbolsToAdd << std::endl;
                m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName2);

                m_log->ClearOss(oss);
                oss << "    " << it->first.GetAddressVal() << " RC: " << int(it->second) << " " << "rbdc" << " " << symbolsToAdd << std::endl;
                m_log->WriteToFile(oss.str());
            }
            rcAllocsLeft--;
        }
    }
    else if ((m_preAllocatedCraSymbols) <= m_availableSymbolsInFrame)
    {
        // share minimum RBDC resources

        // calculate how many symbols left over
        double minRbdcSymbolsLeft = m_availableSymbolsInFrame - m_preAllocatedCraSymbols;

        m_preAllocatedVdbcSymbols = 0;
        // m_preAllocatedRdbcSymbols = minRbdcSymbolsLeft;
        // m_preAllocatedMinRdbcSymbols = minRbdcSymbolsLeft;
        m_preAllocatedRdbcSymbols = 0;
        m_preAllocatedMinRdbcSymbols = 0;

        // sort RCs according to RBDC requests
        CcReqCompare minRbdcCompare = CcReqCompare(m_utAllocs, CcReqCompare::CC_TYPE_MIN_RBDC);
        m_rcAllocs.sort(minRbdcCompare);

        AcceptRequests(CC_LEVEL_CRA);

        m_log->WriteToFile("Share the frame remaining symbols in CC_LEVEL_CRA !!\n");

        uint32_t rcAllocsLeft = m_rcAllocs.size();

        // do share by setting a share to all RC/Minimum RBDC and RC/RBDC allocations
        for (RcAllocContainer_t::iterator it = m_rcAllocs.begin(); it != m_rcAllocs.end() && (minRbdcSymbolsLeft > 0); it++)
        {
            double freeUtSymbols = std::max<double>(0.0, m_maxSymbolsPerCarrier - m_utAllocs.at(it->first).m_allocation.GetTotalSymbols());
            double symbolsToAdd = std::min<double>(freeUtSymbols, (minRbdcSymbolsLeft / rcAllocsLeft));

            // only share symbols to RCs requested RBDC
            if (m_utAllocs.at(it->first).m_request.m_allocInfoPerRc[it->second].m_rbdcSymbols > 0)
            {
                m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_minRbdcSymbols = symbolsToAdd;
                m_utAllocs.at(it->first).m_allocation.m_minRbdcSymbols += symbolsToAdd;

                m_utAllocs.at(it->first).m_allocation.m_allocInfoPerRc[it->second].m_rbdcSymbols = symbolsToAdd;
                m_utAllocs.at(it->first).m_allocation.m_rbdcSymbols += symbolsToAdd;
                minRbdcSymbolsLeft -= symbolsToAdd;

                m_preAllocatedRdbcSymbols += symbolsToAdd;
                m_preAllocatedMinRdbcSymbols += symbolsToAdd;

                m_log->ClearOss(oss);
                oss << it->first.GetAddressVal() << " " << int(it->second) << " " << "minRbdc" << " " << symbolsToAdd << std::endl;
                m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName2);

                m_log->ClearOss(oss);
                oss << "    " << it->first.GetAddressVal() << " RC: " << int(it->second) << " " << "minRbdc" << " " << symbolsToAdd << std::endl;
                m_log->WriteToFile(oss.str());
            }
            rcAllocsLeft--;
        }
    }
    else
    {
        std::cout << "CRA symbols: " << m_preAllocatedCraSymbols << " are greater than available symbols in frame: " << m_availableSymbolsInFrame << "\n";
        std::cout << "CRAs don't fit to frame CAC or configuration error???\n";
    }
}

void
Frame::AcceptRequests(CcLevel_t ccLevel)
{
    for (UtAllocContainer_t::iterator it = m_utAllocs.begin(); it != m_utAllocs.end(); it++)
    {
        // accept first UT level total requests by updating allocation counters
        switch (ccLevel)
        {
        case CC_LEVEL_CRA:
            it->second.m_allocation.m_craSymbols = it->second.m_request.m_craSymbols;
            it->second.m_allocation.m_minRbdcSymbols = 0.0;
            it->second.m_allocation.m_rbdcSymbols = 0.0;
            it->second.m_allocation.m_vbdcSymbols = 0.0;
            break;

        case CC_LEVEL_CRA_MIN_RBDC:
            it->second.m_allocation.m_craSymbols = it->second.m_request.m_craSymbols;
            it->second.m_allocation.m_minRbdcSymbols = it->second.m_request.m_minRbdcSymbols;
            it->second.m_allocation.m_rbdcSymbols = 0.0;
            it->second.m_allocation.m_vbdcSymbols = 0.0;
            break;

        case CC_LEVEL_CRA_RBDC:
            it->second.m_allocation.m_craSymbols = it->second.m_request.m_craSymbols;
            it->second.m_allocation.m_minRbdcSymbols = it->second.m_request.m_minRbdcSymbols;
            it->second.m_allocation.m_rbdcSymbols = it->second.m_request.m_rbdcSymbols;
            it->second.m_allocation.m_vbdcSymbols = 0.0;
            break;

        case CC_LEVEL_CRA_RBDC_VBDC:
            it->second.m_allocation.m_craSymbols = it->second.m_request.m_craSymbols;
            it->second.m_allocation.m_minRbdcSymbols = it->second.m_request.m_minRbdcSymbols;
            it->second.m_allocation.m_rbdcSymbols = it->second.m_request.m_rbdcSymbols;
            it->second.m_allocation.m_vbdcSymbols = it->second.m_request.m_vbdcSymbols;
            break;

        default:
            std::cout << "Not supported CC level!!!\n";
            break;
        }

        // accept first RC specific requests by updating allocation counters
        for (uint32_t i = 0; i < it->second.m_request.m_allocInfoPerRc.size(); i++)
        {
            switch (ccLevel)
            {
            case CC_LEVEL_CRA:
                it->second.m_allocation.m_allocInfoPerRc[i].m_craSymbols = it->second.m_request.m_allocInfoPerRc[i].m_craSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_minRbdcSymbols = 0.0;
                it->second.m_allocation.m_allocInfoPerRc[i].m_rbdcSymbols = 0.0;
                it->second.m_allocation.m_allocInfoPerRc[i].m_vbdcSymbols = 0.0;
                break;

            case CC_LEVEL_CRA_MIN_RBDC:
                it->second.m_allocation.m_allocInfoPerRc[i].m_craSymbols = it->second.m_request.m_allocInfoPerRc[i].m_craSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_minRbdcSymbols = it->second.m_request.m_allocInfoPerRc[i].m_minRbdcSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_rbdcSymbols = 0.0;
                it->second.m_allocation.m_allocInfoPerRc[i].m_vbdcSymbols = 0.0;
                break;

            case CC_LEVEL_CRA_RBDC:
                it->second.m_allocation.m_allocInfoPerRc[i].m_craSymbols = it->second.m_request.m_allocInfoPerRc[i].m_craSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_minRbdcSymbols = it->second.m_request.m_allocInfoPerRc[i].m_minRbdcSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_rbdcSymbols = it->second.m_request.m_allocInfoPerRc[i].m_rbdcSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_vbdcSymbols = 0.0;
                break;

            case CC_LEVEL_CRA_RBDC_VBDC:
                it->second.m_allocation.m_allocInfoPerRc[i].m_craSymbols = it->second.m_request.m_allocInfoPerRc[i].m_craSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_minRbdcSymbols = it->second.m_request.m_allocInfoPerRc[i].m_minRbdcSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_rbdcSymbols = it->second.m_request.m_allocInfoPerRc[i].m_rbdcSymbols;
                it->second.m_allocation.m_allocInfoPerRc[i].m_vbdcSymbols = it->second.m_request.m_allocInfoPerRc[i].m_vbdcSymbols;
                break;

            default:
                std::cout << "Not supported CC level!!!\n";
                break;
            }
        }
    }
}

void
Frame::GenerateTimeSlots(TbtpMsgContainer_t& tbtpContainer, uint32_t maxMsgSizeInBytes, UtAllocInfoContainer_t& utAllocContainer, bool rcBasedAllocationEnabled)
{
    m_log->WriteToFile("Time slots allocation start !!\n");
    
    // variable to watch limit for maximum allowed time slot
    uint32_t timeslotCount = 0;

    if (tbtpContainer.empty())
    {
        std::cout << "TBTP container must contain at least one message.\n";
    }

    TbtpCtrlMsg* tbtpToFill = tbtpContainer.back();

    // sort UTs
    std::vector<Address> uts = SortUts();

    // sort available carriers in the frame
    std::vector<uint16_t> carriers = SortCarriers();

    // go through all allocated UT until there is available carriers

    std::vector<uint16_t>::const_iterator currentCarrier = carriers.begin();
    int64_t carrierSymbolsToUse = m_maxSymbolsPerCarrier;

    for (std::vector<Address>::iterator it = uts.begin(); (it != uts.end()) && (currentCarrier != carriers.end()); it++)
    {
        std::ostringstream oss1;
        uint32_t symbolsAllocated = 0;
        
        // Log TBTP in frame
        uint32_t sfcounter = std::get<0>(tbtpToFill->GetData()->TbtpMessage[it->GetAddressVal()]);
        uint32_t frameID = std::get<1>(tbtpToFill->GetData()->TbtpMessage[it->GetAddressVal()]);
        uint32_t tsCount = std::get<2>(tbtpToFill->GetData()->TbtpMessage[it->GetAddressVal()]).first;
        
        oss1 << "   UT: " << it->GetAddressVal() << ", " <<
                sfcounter << ", " << frameID << ", " << tsCount << "\n";
        m_log->WriteToFile(oss1.str());
        
        // check before the first slot addition that frame info fit in TBTP in addition to time slot
        if (tbtpToFill->GetMsgSizeInBytes() > maxMsgSizeInBytes)
        {
            tbtpToFill = CreateNewTbtp(tbtpContainer);
        }

        // sort RCs in UT using random method.
        std::vector<uint32_t> rcIndices = SortUtRcs(*it);
        std::vector<uint32_t>::const_iterator currentRcIndex = rcIndices.begin();

        int64_t rcSymbolsLeft = m_utAllocs[*it].m_allocation.m_allocInfoPerRc[*currentRcIndex].GetTotalSymbols();

        // generate slots here

        int64_t utSymbolsLeft = m_utAllocs[*it].m_allocation.GetTotalSymbols();
        int64_t utSymbolsToUse = m_maxSymbolsPerCarrier;

        int64_t utSymbolsDemand = utSymbolsLeft;

        m_log->ClearOss(oss1);
        oss1 << "    Carrier Symbols To Use: " << carrierSymbolsToUse << ", ut Symbols Left: " << utSymbolsLeft << ", utSymbolsToUse: " << utSymbolsToUse << ", rc Symbols Left: " << rcSymbolsLeft << "\n";
        m_log->WriteToFile(oss1.str());

        while (utSymbolsLeft > 0)
        {
            TimeSlotConf* timeSlot = NULL;
            
            // create time slot
            if ((currentRcIndex == rcIndices.begin()) && m_utAllocs[*it].m_request.m_ctrlSlotPresent && (m_utAllocs[*it].m_allocation.m_ctrlSlotPresent == false))
            {
                timeSlot = CreateCtrlTimeSlot(*currentCarrier,
                                              utSymbolsToUse,
                                              carrierSymbolsToUse,
                                              utSymbolsLeft,
                                              rcSymbolsLeft,
                                              rcBasedAllocationEnabled);

                if (timeSlot)
                {
                    m_utAllocs[*it].m_allocation.m_ctrlSlotPresent = true;
                }
                else
                {
                    timeSlot = CreateTimeSlot(*currentCarrier,
                                              utSymbolsToUse,
                                              carrierSymbolsToUse,
                                              utSymbolsLeft,
                                              rcSymbolsLeft,
                                              m_utAllocs[*it].m_cno,
                                              rcBasedAllocationEnabled);
                }
            }
            else
            {
                timeSlot = CreateTimeSlot(*currentCarrier,
                                          utSymbolsToUse,
                                          carrierSymbolsToUse,
                                          utSymbolsLeft,
                                          rcSymbolsLeft,
                                          m_utAllocs[*it].m_cno,
                                          rcBasedAllocationEnabled);
            }

            // if creation succeeded, add slot to TBTP and update allocation info container
            if (timeSlot != nullptr)
            {
                if (tbtpToFill->GetMsgSizeInBytes() > maxMsgSizeInBytes)
                {
                    tbtpToFill = CreateNewTbtp(tbtpContainer);
                }

                timeSlot->SetRcIndex(*currentRcIndex);

                // add new time slots to tbtp
                tbtpToFill->SetDaTimeslot(*it, m_frameId, timeSlot);
                timeslotCount++;

                // store needed information to UT allocation container
                Waveform* waveform = m_waveformConf->GetWaveform(timeSlot->GetWaveFormId());

                // update utAllocContainer
                UtAllocInfoContainer_t::iterator utAlloc = GetUtAllocItem(utAllocContainer, *it);
                utAlloc->second.first.at(*currentRcIndex) += waveform->GetPayloadInBytes(); // update rc allocation
                utAlloc->second.second |= m_utAllocs[*it].m_allocation.m_ctrlSlotPresent;

                UtAllocInfoContainer_t::iterator utTsAlloc = GetUtAllocItem(m_utTsAlloc, *it);
                utTsAlloc->second.first.at(*currentRcIndex) += waveform->GetBurstLengthInSymbols();

                symbolsAllocated += waveform->GetBurstLengthInSymbols();

                double startTime = timeSlot->GetStartTime();
                uint32_t waveFormId = timeSlot->GetWaveFormId();
                uint16_t frameCarrierId = timeSlot->GetCarrierId();
                uint8_t rcIndex = timeSlot->GetRcIndex();
                TimeSlotConf::SatTimeSlotType_t slotType = timeSlot->GetSlotType();
                std::string slotType_name = TimeSlotConf::GetSlotTypeName(slotType);
                m_log->ClearOss(oss1);
                oss1 << "    " << startTime << " " << waveFormId << " " << frameCarrierId << " " << int(rcIndex) << " " << slotType_name << " " << m_waveformConf->GetWaveform(waveFormId)->GetBurstLengthInSymbols() << "\n";
                m_log->WriteToFile(oss1.str());

                // frame ID, carrier ID, ts startTime (mu s), (ts used wf), wf len (mu s), used UT
                double wfLen = m_waveformConf->GetWaveform(waveFormId)->GetBurstLengthInSymbols()/m_frameConf->GetSymbolRateInBauds();
                m_log->ClearOss(oss1);
                oss1 << int(m_frameId) << " " << int(frameCarrierId) << " " << startTime*std::pow(10,6) << " " << wfLen*std::pow(10,6) << " " << waveFormId << " " << it->GetAddressVal() << " " << waveform->GetPayloadInBytes() << "\n";
                m_log->WriteToFile(oss1.str(),m_log->GetFilePath(),"TsAlloc");
            }
            else
            {
                m_log->ClearOss(oss1);
                oss1 << "    Time slot is NULL !!\n";
                m_log->WriteToFile(oss1.str());
            }

            m_log->ClearOss(oss1);
            oss1 << "    Carrier Symbols To Use: " << carrierSymbolsToUse << ", ut Symbols Left: " << utSymbolsLeft << ", utSymbolsToUse: " << utSymbolsToUse << ", rc Symbols Left: " << rcSymbolsLeft << "\n";
            m_log->WriteToFile(oss1.str());

            // select new carrier to use
            if (carrierSymbolsToUse <= 0) // if the carrier symbols are used up, use the next carrier for allocation.
            {
                carrierSymbolsToUse = m_maxSymbolsPerCarrier;
                currentCarrier++;

                m_log->WriteToFile("    New carrier !!\n");
            
                if (currentCarrier == carriers.end())
                {
                    // stop if no more carriers left
                    utSymbolsLeft = 0;
                    m_log->WriteToFile("No more carriers !!\n");
                }
            }

            // select new RC to use
            if (rcSymbolsLeft <= 0) // if the rc of UT is satisfied, select the next rc for allocation
            {
                currentRcIndex++;

                if (currentRcIndex == rcIndices.end())
                {
                    // stop if last RC handled
                    utSymbolsLeft = 0;
                }
                else
                {
                    rcSymbolsLeft = m_utAllocs[*it].m_allocation.m_allocInfoPerRc[*currentRcIndex].GetTotalSymbols();
                }
            }

            // carrier limit for UT reached, so we need to stop because time slot cannot generated anymore
            if ((utSymbolsToUse <= 0) || (currentCarrier == carriers.end()))
            {
                utSymbolsLeft = 0;
            }
        }

        m_log->ClearOss(oss1);
        oss1 << "    Total allocated symbols: " << symbolsAllocated << "\n";
        m_log->WriteToFile(oss1.str());

        if (symbolsAllocated < utSymbolsDemand)
        {
            m_log->WriteToFile("    UT unsatisfied !!\n");
        }
        
        m_utAllocs[*it].m_allocation.m_ctrlSlotPresent = false;
    }

    m_utTsAllocBytes = utAllocContainer;

    m_log->WriteToFile("Time slots allocation is completed !!\n\n");
}

std::vector<Address>
Frame::SortUts()
{
    std::vector<Address> uts;

    for (UtAllocContainer_t::const_iterator it = m_utAllocs.begin(); it != m_utAllocs.end(); it++)
    {
        uts.push_back(it->first);
    }

    // sort UTs using random method.
    std::default_random_engine rng(static_cast<unsigned>(std::time(nullptr)));
    std::shuffle(uts.begin(), uts.end(), rng);

    return uts;
}

std::vector<uint16_t>
Frame::SortCarriers()
{
    std::vector<uint16_t> carriers;

    for (uint16_t i = 0; i < m_maxCarrierCount; ++i)
    {
        carriers.push_back(i);
    }

    // sort available carriers using random methods.
    std::default_random_engine rng(static_cast<unsigned>(std::time(nullptr)));
    std::shuffle(carriers.begin(), carriers.end(), rng);

    return carriers;
}

std::vector<uint32_t>
Frame::SortUtRcs(Address ut)
{
    std::vector<uint32_t> rcIndices;

    for (uint32_t i = 0; i < m_utAllocs[ut].m_allocation.m_allocInfoPerRc.size(); i++)
    {
        rcIndices.push_back(i);
    }

    // we need to sort (or shuffle) only when there are at least two RCs in addition to RC 0, because RC 0 is always first in the list
    if (rcIndices.size() > 2)
    {
        // sort RCs in UT using random method.
        std::default_random_engine rng(static_cast<unsigned>(std::time(nullptr)));
        std::shuffle(rcIndices.begin() + 1, rcIndices.end(), rng);
    }

    return rcIndices;
}

TbtpCtrlMsg*
Frame::CreateNewTbtp(TbtpMsgContainer_t& tbtpContainer)
{
    if (tbtpContainer.empty())
    {
        std::cout << "TBTP container is empty\n";
    }

    // need to set the superframe counter with tbtp msg.
    TbtpCtrlMsg* newTbtp = new TbtpCtrlMsg();
    newTbtp->SetSfCounter(tbtpContainer.back()->GetSfCounter());
    tbtpContainer.push_back(newTbtp);

    return newTbtp;
}

Frame::UtAllocInfoContainer_t::iterator
Frame::GetUtAllocItem(UtAllocInfoContainer_t& allocContainer, Address ut)
{
    UtAllocInfoContainer_t::iterator utAlloc = allocContainer.find(ut);

    if (utAlloc == allocContainer.end())
    {
        UtAllocInfoItem_t rcAllocs;

        rcAllocs.second = false;
        rcAllocs.first =
            std::vector<uint32_t>(m_utAllocs[ut].m_allocation.m_allocInfoPerRc.size(), 0);

        std::pair<UtAllocInfoContainer_t::iterator, bool> result = allocContainer.insert(std::make_pair(ut, rcAllocs));

        if (result.second)
        {
            utAlloc = result.first;
        }
        else
        {
            std::cout << "UT cannot be added to map!!!\n";
        }
    }
    return utAlloc;
}

TimeSlotConf*
Frame::CreateTimeSlot(uint16_t carrierId, int64_t& utSymbolsToUse, int64_t& carrierSymbolsToUse, int64_t& utSymbolsLeft, int64_t& rcSymbolsLeft, double cno, bool rcBasedAllocationEnabled)
{
    // symbol resources
    TimeSlotConf* timeSlotConf = NULL;
    int64_t symbolsToUse = std::min<int64_t>(carrierSymbolsToUse, utSymbolsToUse); // carrierSymbolsToUse: the symbols in carrier can use. utSymbolsToUse: the remaining symbol quotas that ut can obtain
    uint32_t waveformId = 0;
    int64_t timeSlotSymbols = 0;

    // determine the time slot length (waveform length)
    if (rcBasedAllocationEnabled || (symbolsToUse + m_guardTimeSymbols < utSymbolsLeft))
    {
        timeSlotSymbols = GetOptimalBurtsLengthInSymbols(symbolsToUse, rcSymbolsLeft, cno, waveformId);
    }
    else
    {
        timeSlotSymbols = GetOptimalBurtsLengthInSymbols(symbolsToUse, utSymbolsLeft, cno, waveformId);
    }

    if (timeSlotSymbols == 0)
    {
        if (rcSymbolsLeft > 0)
        {
            if (carrierSymbolsToUse + m_guardTimeSymbols <= utSymbolsToUse)
            {
                carrierSymbolsToUse -= symbolsToUse;
                carrierSymbolsToUse -= m_guardTimeSymbols;
            }

            utSymbolsToUse -= symbolsToUse;
            utSymbolsToUse -= m_guardTimeSymbols;
        }
    }
    else if (rcSymbolsLeft > 0)
    {
        // create time slot conf
        double symbolrate = m_frameConf->GetSymbolRateInBauds();
        double startTime = (m_maxSymbolsPerCarrier - carrierSymbolsToUse + m_guardTimeSymbols / 2) / symbolrate; // convert symbol to seconds
        timeSlotConf = new TimeSlotConf(startTime, waveformId, carrierId, TimeSlotConf::SLOT_TYPE_TRC);

        // update symbol resources
        if (timeSlotConf)
        {
            carrierSymbolsToUse -= timeSlotSymbols;
            utSymbolsToUse -= timeSlotSymbols;

            carrierSymbolsToUse -= m_guardTimeSymbols;
            utSymbolsToUse -= m_guardTimeSymbols;

            if (rcBasedAllocationEnabled)
            {
                utSymbolsLeft -= std::min(rcSymbolsLeft, timeSlotSymbols);
            }
            else
            {
                utSymbolsLeft -= timeSlotSymbols;
            }

            rcSymbolsLeft -= timeSlotSymbols;
        }
    }
    
    return timeSlotConf;
}

uint32_t
Frame::GetOptimalBurtsLengthInSymbols(int64_t symbolsToUse, int64_t symbolsLeft, double cno, uint32_t& waveformId) // get best time slot length
{
    uint32_t burstLength = 0;

    for (WaveformConf::BurstLengthContainer_t::const_iterator it = m_burstLenghts.begin(); it != m_burstLenghts.end(); it++) // length: 536, 1616
    {
        uint32_t newLength = *it;
        uint32_t selectedWaveformId = 0;

        // waveformId = m_waveformConf->GetDefaultWaveformId(); // default time slot length
        // burstLength = newLength;

        double cnoThreshold = std::numeric_limits<double>::quiet_NaN();
        bool waveformFound = m_waveformConf->GetBestWaveformId(cno,m_frameConf->GetSymbolRateInBauds(),selectedWaveformId,cnoThreshold,*it);

        if (waveformFound) // the best waveform in length 536 (1616) is found
        {
            newLength = m_waveformConf->GetWaveform(selectedWaveformId)->GetBurstLengthInSymbols();
        }

        if (symbolsToUse >= newLength) // length does not greater than symbolsToUse
        {
            // the selectedWaveform length is cloest to symbolsLeft
            if (burstLength < symbolsLeft)
            {
                if (burstLength < newLength)
                {
                    burstLength = newLength;
                    waveformId = selectedWaveformId;
                }
            }
            else if ((newLength - symbolsLeft) < (burstLength - symbolsLeft))
            {
                burstLength = newLength;
                waveformId = selectedWaveformId;
            }
        }
    }

    return burstLength;
}

bool
Frame::GetBestWaveform(double cno, uint32_t& waveFormId, double& cnoThreshold) const
{
    bool cnoSupported = m_waveformConf->GetBestWaveformId(cno,m_frameConf->GetSymbolRateInBauds(),waveFormId,cnoThreshold,m_waveformConf->GetDefaultBurstLength());

    return cnoSupported; // return true if there is waveform has been found according to UT CNO.
}

TimeSlotConf*
Frame::CreateCtrlTimeSlot(uint16_t carrierId,int64_t& utSymbolsToUse,int64_t& carrierSymbolsToUse,int64_t& utSymbolsLeft,int64_t& rcSymbolsLeft,bool rcBasedAllocationEnabled)
{
    TimeSlotConf* timeSlotConf = NULL;
    int64_t symbolsToUse = std::min<int64_t>(carrierSymbolsToUse, utSymbolsToUse);

    int64_t timeSlotSymbols = m_mostRobustWaveform->GetBurstLengthInSymbols();

    if (timeSlotSymbols + m_guardTimeSymbols <= symbolsToUse)
    {
        double startTime = (m_maxSymbolsPerCarrier - carrierSymbolsToUse + m_guardTimeSymbols/2)/m_frameConf->GetSymbolRateInBauds();
        
        timeSlotConf = new TimeSlotConf(startTime,m_mostRobustWaveform->GetWfID(),carrierId,TimeSlotConf::SatTimeSlotType_t::SLOT_TYPE_C);

        carrierSymbolsToUse -= timeSlotSymbols;
        utSymbolsToUse -= timeSlotSymbols;

        carrierSymbolsToUse -= m_guardTimeSymbols;
        utSymbolsToUse -= m_guardTimeSymbols;

        if (rcBasedAllocationEnabled)
        {
            utSymbolsLeft -= std::min(rcSymbolsLeft, timeSlotSymbols);
        }
        else
        {
            utSymbolsLeft -= timeSlotSymbols;
        }

        rcSymbolsLeft -= timeSlotSymbols;
    }

    return timeSlotConf;
}

Frame::CcReqCompare::CcReqCompare(const UtAllocContainer_t& utAllocContainer,CcReqCompare::CcReqType_t ccReqType)
    : m_utAllocContainer(utAllocContainer),
      m_ccReqType(ccReqType)
{
}

bool
Frame::CcReqCompare::operator()(RcAllocItem_t rcAlloc1, RcAllocItem_t rcAlloc2)
{
    bool result = false;

    switch (m_ccReqType)
    {
        case CC_TYPE_MIN_RBDC:
            result = (m_utAllocContainer.at(rcAlloc1.first)
                        .m_request.m_allocInfoPerRc[rcAlloc1.second]
                        .m_minRbdcSymbols < m_utAllocContainer.at(rcAlloc2.first)
                                                .m_request.m_allocInfoPerRc[rcAlloc2.second]
                                                .m_minRbdcSymbols);
            break;

        case CC_TYPE_RBDC:
            result = (m_utAllocContainer.at(rcAlloc1.first)
                        .m_request.m_allocInfoPerRc[rcAlloc1.second]
                        .m_rbdcSymbols < m_utAllocContainer.at(rcAlloc2.first)
                                            .m_request.m_allocInfoPerRc[rcAlloc2.second]
                                            .m_rbdcSymbols);
            break;

        case CC_TYPE_VBDC:
            result = (m_utAllocContainer.at(rcAlloc1.first)
                        .m_request.m_allocInfoPerRc[rcAlloc1.second]
                        .m_vbdcSymbols < m_utAllocContainer.at(rcAlloc2.first)
                                            .m_request.m_allocInfoPerRc[rcAlloc2.second]
                                            .m_vbdcSymbols);
            break;

        default:
            std::cout << "Invalid CC type!!!\n";
            break;
    }

    return result;
}

void
Frame::Statistic()
{
    ut_total_req_bytes = 0;
    double ut_data_rate_unsatisfied_num = 0;
    for (auto utReq : m_utReqBytes)
    {
        double utReqKbps = 0.0;
        for (uint32_t i = 0; i < utReq->m_reqPerRc.size(); i++)
        {
            uint32_t cra = utReq->m_reqPerRc[i].m_craBytes;
            uint32_t rbdc = utReq->m_reqPerRc[i].m_rbdcBytes;
            uint32_t vbdc = utReq->m_reqPerRc[i].m_vbdcBytes;
            ut_total_req_bytes += (cra + rbdc + vbdc);

            utReqKbps += (cra + rbdc + vbdc)*8.0/1000.0/m_frameConf->GetTargetDuration();
        }

        UtAllocInfoContainer_t::iterator utAllocBytes = GetUtAllocItem(m_utTsAllocBytes, utReq->m_address);
        auto utRcTsAllocBytes = utAllocBytes->second.first;
        auto utTsAllocBytes = std::accumulate(utRcTsAllocBytes.begin(), utRcTsAllocBytes.end(), 0);
        auto utTsAllocKbits = utTsAllocBytes*8/1000;
        auto utTsAllocKbps = utTsAllocKbits/m_frameConf->GetDuration();

        if(utReqKbps > utTsAllocKbps)
        {
            ut_data_rate_unsatisfied_num ++;
        }
    }
    avg_ut_req_bytes = ut_total_req_bytes/m_utReqBytes.size();
    
    throughput = m_preAllocatedCraSymbols + m_preAllocatedRdbcSymbols + m_preAllocatedVdbcSymbols;
    
    frame_util_ratio = throughput/m_totalSymbolsInFrame;
    
    ut_avg_throughput = throughput/m_utAllocs.size();
    
    double a = 0, b = 0, c = 0, d = 0, e = 0, f = 0;
    ut_total_request = 0;
    double ut_starvation_num = 0;
    double ut_unsatisfied_num = 0;
    double ut_starvation_num_v2 = 0;
    double ut_unsatisfied_num_v2 = 0;
    double utRcTsAlloc_unsatisfied_num = 0;
    double utRcNum = 0;
    double totalUtTsAllocKbps = 0;
    double totalUtTsAllocBytes = 0;
    for (UtAllocContainer_t::iterator utAllo = m_utAllocs.begin(); utAllo != m_utAllocs.end(); ++utAllo)
    {             
        // pre-allocation statistic
        
            double ut_alloc_symbols = utAllo->second.m_allocation.GetTotalSymbols();
            a += ut_alloc_symbols;
            b += std::pow(ut_alloc_symbols,2);
            
            ut_total_request += utAllo->second.m_original_req.GetTotalSymbols();
            
            if(ut_alloc_symbols <= 0)
            {
                ut_starvation_num ++;
            }
            
            if(utAllo->second.m_original_req.GetTotalSymbols() > utAllo->second.m_allocation.GetTotalSymbols())
            {
                ut_unsatisfied_num ++;
            }

        // time slot allocation statistic (symbols)

            UtAllocInfoContainer_t::iterator utTsAlloc = GetUtAllocItem(m_utTsAlloc, utAllo->first);

            auto utRcTsAlloc = utTsAlloc->second.first;
            auto utTotalTsAlloc = std::accumulate(utRcTsAlloc.begin(), utRcTsAlloc.end(), 0);

            for(uint32_t i = 0; i < utRcTsAlloc.size(); i++)
            {
                uint32_t utRcAllocSymbols = utAllo->second.m_allocation.m_allocInfoPerRc[i].GetTotalSymbols();
                if(utRcTsAlloc[i] < utRcAllocSymbols)
                {
                    utRcTsAlloc_unsatisfied_num ++;
                }
                utRcNum ++;
            }
            
            c += utTotalTsAlloc;
            d += std::pow(utTotalTsAlloc,2);
            
            if(utTotalTsAlloc <= 0)
            {
                ut_starvation_num_v2 ++;
            }
            
            if(utTotalTsAlloc < utAllo->second.m_allocation.GetTotalSymbols())
            {
                ut_unsatisfied_num_v2 ++;
            }

        // time slot allocation statistic (kbps)
            
            UtAllocInfoContainer_t::iterator utAllocBytes = GetUtAllocItem(m_utTsAllocBytes, utAllo->first);
            auto utRcTsAllocBytes = utAllocBytes->second.first;
            auto utTsAllocBytes = std::accumulate(utRcTsAllocBytes.begin(), utRcTsAllocBytes.end(), 0);
            auto utTsAllocKbits = utTsAllocBytes*8/1000;
            auto utTsAllocKbps = utTsAllocKbits/m_frameConf->GetDuration();
            totalUtTsAllocKbps += utTsAllocKbps;
            totalUtTsAllocBytes += utTsAllocBytes;

            e += utTsAllocKbps;
            f += std::pow(utTsAllocKbps,2);
    }
    ut_fairness_idx = std::pow(a,2)/(m_utAllocs.size()*b);
    
    ut_starvation_ratio = ut_starvation_num/m_utAllocs.size();

    ut_unsatisfied_ratio = ut_unsatisfied_num/m_utAllocs.size();

    ut_average_request = ut_total_request/m_utAllocs.size();

    ut_fairness_idx_v2 = std::pow(c,2)/(m_utAllocs.size()*d);

    ut_unsatisfied_ratio_v2 = ut_unsatisfied_num_v2/m_utAllocs.size();

    ut_starvation_ratio_v2 = ut_starvation_num_v2/m_utAllocs.size();

    utRcTsAlloc_unsatisfied_ratio = utRcTsAlloc_unsatisfied_num/utRcNum;

    ut_avg_tsAlloc_Kbps = totalUtTsAllocKbps/m_utAllocs.size();

    avg_ut_tsAlloc_bytes = totalUtTsAllocBytes/m_utAllocs.size();

    ut_avg_tsAlloc_symbols = c/m_utAllocs.size();

    ut_data_rate_unsatisfied_ratio = ut_data_rate_unsatisfied_num/m_utAllocs.size();

    ut_data_rate_fairness_index = std::pow(e,2)/(m_utAllocs.size()*f);
}

double
Frame::GetFrameBw()
{
    return m_frameConf->GetBandwidth();
}

}
