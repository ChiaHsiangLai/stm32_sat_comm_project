#pragma once
#include "Includes.hpp"

#include "frame.hpp"

namespace tron
{

class SuperFrameConf;
class FrameConf;

class SuperFrame
{
    public:

        // Construct the superframe from its configuration and set the base path for log output.
        SuperFrame(SuperFrameConf* sfConf, std::string basePath);

        // Distribute the pre-allocation symbol budget across all frames given the list of UT requests.
        void PreAllocateSymbols(Frame::FrameReqContainer_t& allocReqs);

        // Clear all per-frame allocations to prepare for a new scheduling round.
        void RemoveAllocations();

        // Find the best frame for a single UT request and perform the allocation.
        bool AllocateToFrame(Frame::FrameReq* frameReq);

        // Return the static configuration object that describes this superframe's structure.
        SuperFrameConf* GetSuperframeConf()
        {
            return m_superframeConf;
        }

        // Translate all frame allocations into TBTP time-slot messages and populate the TBTP container.
        void GenerateTimeSlots(Frame::TbtpMsgContainer_t& tbtpContainer, uint32_t maxMsgSizeInBytes, Frame::UtAllocInfoContainer_t& utAllocContainer);

        // Return a pointer to the frame with the given index.
        Frame* GetFrame(uint8_t id)
        {
            return m_frames[id];
        }

        // Return the number of frames currently instantiated in this superframe.
        uint32_t GetAllocatedFrameNum()
        {
            return m_frames.size();
        }

        // Inject the logger so scheduling events can be written to the beam scheduler log.
        void SetLog(LOG* log)
        {
            m_log = log;
        }

    private:

        LOG* m_log;                             // logger for recording superframe scheduling events

        typedef std::vector<Frame*> FrameContainer_t;
        FrameContainer_t m_frames;              // ordered list of frames that form this superframe

        double m_targetLoad;                    // desired frame utilisation ratio used during pre-allocation

        bool m_fcaEnabled;                      // whether free-capacity assignment is allowed after CRA/RBDC/VBDC

        typedef std::map<Frame*, uint32_t> SupportedFramesMap_t; // <Frame, wf ID>

        // Try to allocate a request at a given CC level across the set of frames that support the UT's waveform.
        bool AllocateBasedOnCc(Frame::CcLevel_t cc, Frame::FrameReq* frameReq, SupportedFramesMap_t supportedFrames);

        uint32_t m_minCarrierPayloadInBytes;    // smallest burst payload across all frames, limits minimum allocation

        uint32_t m_mostRobustSlotPayloadInBytes; // payload of a burst using the most robust waveform

        uint32_t m_minimumRateBasedBytesLeft;   // remaining byte budget for rate-based allocations this round

        double m_totalBandwidth;                // total RF bandwidth summed across all frames in Hz

        SuperFrameConf* m_superframeConf;       // static structure describing frames, carriers, and RA channels

        bool m_rcBasedAllocationEnabled;        // when true, time-slots are assigned per return-channel index
};

}
