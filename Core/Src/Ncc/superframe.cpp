#include "Includes.hpp"

#include "frame.hpp"
#include "superframe.hpp"
#include "frameConf.hpp"
#include "superframeConf.hpp"
#include "log.hpp"
#include "waveform.hpp"
#include "config.hpp"
#include "controlMessage.hpp"

namespace tron
{

SuperFrame::SuperFrame(SuperFrameConf* sfConf, std::string basePath) :
m_fcaEnabled(true),
m_rcBasedAllocationEnabled(true)
{
    // create superframe with the frames using the input superframe configuration
    
    m_superframeConf = sfConf;

    Config& configs = Config::GetInstance();
    m_fcaEnabled = (configs.GetValue("FcaEnable") == "true");
    m_rcBasedAllocationEnabled = (configs.GetValue("RcBasedAllocation") == "true");

    uint32_t currentMinCarrierPayloadInBytes = std::numeric_limits<uint32_t>::max();
    uint32_t currentMostRobustSlotPayloadInBytes = std::numeric_limits<uint32_t>::max();

    for (uint8_t i = 0; i < sfConf->GetFrameCount(); i++)
    {
        // create the frame with the default frame configuration
        FrameConf* frameConf = sfConf->GetFrameConf(i);
        if (!frameConf->IsRandomAccess())
        {
            Frame* frame = new Frame(frameConf, i);
            
            std::ostringstream oss;
            oss << "Frame" << int(i) << "LogFile";
            LOG* frameLog = new LOG(basePath,oss.str());
            frame->SetLog(frameLog);
            
            // store the frame
            m_frames.push_back(frame);

            uint32_t minCarrierPayloadInBytes = frame->GetCarrierMinPayloadInBytes();

            if (minCarrierPayloadInBytes < currentMinCarrierPayloadInBytes)
            {
                currentMinCarrierPayloadInBytes = minCarrierPayloadInBytes;
                m_minCarrierPayloadInBytes = minCarrierPayloadInBytes;
            }

            uint32_t mostRobustSlotPayloadInBytes = frame->GetMostRobustWaveform()->GetPayloadInBytes();

            if (mostRobustSlotPayloadInBytes < currentMostRobustSlotPayloadInBytes)
            {
                currentMostRobustSlotPayloadInBytes = mostRobustSlotPayloadInBytes;
                m_mostRobustSlotPayloadInBytes = mostRobustSlotPayloadInBytes;
            }

            m_minimumRateBasedBytesLeft += frame->GetCarrierCount() * minCarrierPayloadInBytes;
            m_totalBandwidth += frame->GetCarrierBandwidthHz(true);
        }
    }
}

void
SuperFrame::PreAllocateSymbols(Frame::FrameReqContainer_t& frameReqs)
{
    RemoveAllocations();
    
    for (Frame::FrameReqContainer_t::iterator itReq = frameReqs.begin(); itReq != frameReqs.end(); itReq++)
    {
        AllocateToFrame(*itReq);
    }

    for (FrameContainer_t::iterator it = m_frames.begin(); it != m_frames.end(); it++)
    {
        (*it)->PreAllocateSymbols(m_targetLoad = 1, m_fcaEnabled);
    }
};

void
SuperFrame::RemoveAllocations()
{
    for (FrameContainer_t::iterator it = m_frames.begin(); it != m_frames.end(); it++)
    {
        (*it)->Reset();
    }
}

bool
SuperFrame::AllocateToFrame(Frame::FrameReq* frameReq)
{
    bool allocated = false;

    SupportedFramesMap_t supportedFrames;

    // find supported symbol rates (frames)
    for (auto& frame : m_frames)
    {        
        // select waveforms based on CNO
        uint32_t waveformId = 0;
        double cnoThreshold = std::numeric_limits<double>::quiet_NaN();
        if (frame->GetCarrierCount() && frame->GetBestWaveform(frameReq->m_cno, waveformId, cnoThreshold))
        {
            supportedFrames.insert(std::make_pair(frame, waveformId));
        }

        // Default waveforms
        // uint32_t waveformId = frame->GetWfconf()->GetDefaultWaveformId();
        // supportedFrames.insert(std::make_pair(frame, waveformId));
    }
    
    if (!supportedFrames.empty())
    {
        // allocate with CC level CRA + RBDC + VBDC
        allocated = AllocateBasedOnCc(Frame::CC_LEVEL_CRA_RBDC_VBDC, frameReq, supportedFrames);

        if (!allocated)
        {
            // allocate with CC level CRA + RBDC
            allocated = AllocateBasedOnCc(Frame::CC_LEVEL_CRA_RBDC, frameReq, supportedFrames);

            if (!allocated)
            {
                // allocate with CC level CRA + MIM RBDC
                allocated = AllocateBasedOnCc(Frame::CC_LEVEL_CRA_MIN_RBDC, frameReq, supportedFrames);

                if (!allocated)
                {
                    // allocate with CC level CRA
                    allocated = AllocateBasedOnCc(Frame::CC_LEVEL_CRA, frameReq, supportedFrames);
                }
            }
        }

    }
    return allocated;
}

bool
SuperFrame::AllocateBasedOnCc(Frame::CcLevel_t ccLevel, Frame::FrameReq* frameReq, SupportedFramesMap_t frames)
{
    double loadInSymbols = 0;
    SupportedFramesMap_t::const_iterator selectedFrame = frames.begin();

    // find the lowest load frame form supported frames
    for (SupportedFramesMap_t::const_iterator it = frames.begin(); it != frames.end(); it++)
    {
        if (it == frames.begin())
        {
            loadInSymbols = it->first->GetCcLoad(ccLevel);
        }
        else if (it->first->GetCcLoad(ccLevel) < loadInSymbols)
        {
            selectedFrame = it;
            loadInSymbols = it->first->GetCcLoad(ccLevel);
        }
    }

    std::ostringstream oss;
    oss << "Pre-allocate frame symbols for UT: " << frameReq->m_address.GetAddressVal() << "\n";
    selectedFrame->first->GetLog()->WriteToFile(oss.str());
    return selectedFrame->first->Allocate(ccLevel, frameReq, selectedFrame->second);
}

void
SuperFrame::GenerateTimeSlots(Frame::TbtpMsgContainer_t& tbtpContainer, uint32_t maxMsgSizeInBytes, Frame::UtAllocInfoContainer_t& utAllocContainer)
{
    if (tbtpContainer.empty())
    {
        std::cout << "TBTP container must contain at least one message.\n";
    }

    for (FrameContainer_t::iterator it = m_frames.begin(); it != m_frames.end(); it++)
    {
        (*it)->GenerateTimeSlots(tbtpContainer, maxMsgSizeInBytes, utAllocContainer, m_rcBasedAllocationEnabled);
    }

    // -----------------------------------------------------------------
        // std::ostringstream oss;
        // std::map<std::string, std::vector<double>> utRcAlloc;
        // for(auto tbtp : tbtpContainer)
        // {
        //     for(auto tsConfsMap : tbtp->GetData()->TbtpMessage)
        //     {
        //         auto utAddr = tsConfsMap.first;

        //         if (utRcAlloc.find(utAddr) == utRcAlloc.end())
        //         {
        //             utRcAlloc[utAddr] = {0.0,0.0,0.0,0.0};
        //         }

        //         auto frameID = std::get<1>(tsConfsMap.second);
        //         auto tsConfs = std::get<2>(tsConfsMap.second).second;  
        //         for(auto tsConf : tsConfs)
        //         {
        //             uint8_t rcIdx = tsConf->GetRcIndex();
        //             uint32_t wfID = tsConf->GetWaveFormId();
        //             double tsLen = m_superframeConf->GetFrameConf(frameID)->GetWaveformConf()->GetWaveform(wfID)->GetBurstLengthInSymbols();
        //             utRcAlloc[utAddr][rcIdx] += tsLen;
        //         }
        //     }
        // }        
        // for(auto rcAlloc : utRcAlloc)
        // {
        //     m_log->ClearOss(oss);
        //     oss << rcAlloc.second[0] << " " << rcAlloc.second[1] << " " << rcAlloc.second[2] << " " << rcAlloc.second[3] << std::endl;
            
        //     std::string fileName = "UT_" + rcAlloc.first + "_tsAllocPerRC";
        //     std::ofstream outFile(m_log->GetFilePath() + fileName, std::ios::trunc);

        //     m_log->WriteToFile(oss.str(),m_log->GetFilePath(),fileName);
        // }
    // -----------------------------------------------------------------
}

}
