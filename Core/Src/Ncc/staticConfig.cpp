#include "Includes.hpp"
#include "staticConfig.hpp"
#include "config.hpp"

// Transcribed verbatim from mininet-v2/data/Net_Configurations.txt.

namespace tron
{

void LoadStaticConfig()
{
    Config& c = Config::GetInstance();

    c.SetValue("AcmEnable", "false");
    c.SetValue("AppInterfaceProto", "tcp");
    c.SetValue("CR_SENDING_ENABLE", "true");
    c.SetValue("CR_SENDING_PERIOD", "3");
    c.SetValue("ConstantRate", "10");
    c.SetValue("CrdsaAllowed", "true");
    c.SetValue("DefaultControlRandomizationInterval", "100");
    c.SetValue("DefaultWfId", "17");
    c.SetValue("DynamicRatePersistence", "7");
    c.SetValue("EssaAllowed", "true");
    c.SetValue("FcaEnable", "false");
    c.SetValue("Frame0Bandwidth", "250");
    c.SetValue("Frame0CarrierBandwidth", "0.3125");
    c.SetValue("Frame0LogonEnable", "false");
    c.SetValue("Frame0RaEnable", "true");
    c.SetValue("Frame0RollOffFactor", "0.2");
    c.SetValue("Frame0SpacingFactor", "0.3");
    c.SetValue("Frame0SpreadingFactor", "1");
    c.SetValue("Frame1Bandwidth", "50");
    c.SetValue("Frame1CarrierBandwidth", "0.625");
    c.SetValue("Frame1LogonEnable", "false");
    c.SetValue("Frame1RaEnable", "true");
    c.SetValue("Frame1RollOffFactor", "0.2");
    c.SetValue("Frame1SpacingFactor", "0.3");
    c.SetValue("Frame1SpreadingFactor", "1");
    c.SetValue("Frame2Bandwidth", "50");
    c.SetValue("Frame2CarrierBandwidth", "1.25");
    c.SetValue("Frame2LogonEnable", "false");
    c.SetValue("Frame2RaEnable", "false");
    c.SetValue("Frame2RollOffFactor", "0.2");
    c.SetValue("Frame2SpacingFactor", "0.3");
    c.SetValue("Frame2SpreadingFactor", "1");
    c.SetValue("FrameCount", "3");
    c.SetValue("HoEnable", "false");
    c.SetValue("MaxServiceRate", "10000");
    c.SetValue("MaxVolunmBytes", "100");
    c.SetValue("MinServiceRate", "10");
    c.SetValue("NccIperfFwdEnabled", "false");
    c.SetValue("RaEnable", "false");
    c.SetValue("RaServiceCount", "1");
    c.SetValue("RbdcAllowed", "true");
    c.SetValue("RcBasedAllocation", "false");
    c.SetValue("RcCount", "4");
    c.SetValue("SendDummyPktEnabled", "false");
    c.SetValue("SendHeartbeatMsgEnabled", "false");
    c.SetValue("SlottedAlohaAllowed", "true");
    c.SetValue("StatisticWindowSize", "1");
    c.SetValue("Superframe0TargetDuration", "1");
    c.SetValue("UeFairSchedulingEnabled", "true");
    c.SetValue("Ut_PacketSizeBytes", "166");
    c.SetValue("VbdcAllowed", "false");
    c.SetValue("VolumeBacklogPersistence", "7");
    // WfConfigFilePath / WfLinkResultDataPath are not set: the embedded WaveformConf
    // reads its data from the static tables in waveformDataStatic.hpp instead of
    // opening these paths (see waveformconf.cpp).
    c.SetValue("isTcPktViaSat", "false");
}

}
