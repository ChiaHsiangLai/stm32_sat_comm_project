#pragma once
#include "Includes.hpp"

namespace tron
{

// Distinguishes whether a DAMA burst slot is short, long, or supports both lengths
enum class WaveFormBurstLength
{
    UNKNOWN_BURST,
    SHORT_BURST,
    LONG_BURST,
    SHORT_AND_LONG_BURST
};

// Identifies the semantic type of a per-packet tag so the tag list can be searched without casting
enum class TagType : uint32_t
{
    CTRL_MSG,
    E2E_ADDRESS,
    MAC_ADDRESS,
    GND_STATION_ADDRESS,
    TRC,
    PACKET_ID,
    SEND_TIME,
    SEGMENT
};

// Discriminates the control-plane message sub-class carried inside a CtrlMsgTag or CtrlMsg payload
enum class CtrlMsgType : uint32_t
{
    DUMMY_MSG,
    LOGON_CTRL_MSG,
    LOGON_RESPONSE_CTRL_MSG,
    CAPACITY_REQUEST_CTRL_MSG,
    TBTP_CTRL_MSG,
    LOGOFF_CTRL_MSG,
    HEARTBEAT_CTRL_MSG,
    HANDOVER_CTRL_MSG,
    DISCONNECT_CTRL_MSG,
    HANDOVER_NOTIFICATION_CTRL_MSG
};

// Specifies the address family so serialization and display routines pick the right format
enum class AddressType : uint8_t
{
    MAC48
};

// Identifies the QoS class of a user-plane traffic message (currently only best-effort)
enum class TcMsgType : uint32_t
{
    BEST_EFFORT
};

// Encodes the DAMA capacity-request category per DVB-RCS2 (RBDC/VBDC/AVBDC/unknown)
enum class CapacityCategory : uint8_t
{
    DA_UNKNOWN = 0,
    DA_RBDC = 1,
    DA_VBDC = 2,
    DA_AVBDC = 3
};

// Selects which bandwidth figure is referenced when querying a carrier (allocated, occupied, or effective)
enum class CarrierBandwidthType
{
    ALLOCATED_BANDWIDTH,
    OCCUPIED_BANDWIDTH,
    EFFECTIVE_BANDWIDTH
};

// Classifies a queue or packet into a DiffServ-like flow so per-flow scheduling policies apply
enum class FlowType
{
    CONTROL_FLOW,
    EF_FLOW,
    AF_FLOW,
    BE_FLOW
};

// Selects which random-access scheme triggered a transmission opportunity
enum class RandomAccessTriggerType : uint8_t
{
    RA_TRIGGER_TYPE_SLOTTED_ALOHA = 0,
    RA_TRIGGER_TYPE_CRDSA = 1,
    RA_TRIGGER_TYPE_ESSA = 2
};

// Describes the action the RA engine should take for a given Tx opportunity slot
enum class RandomAccessTxOpportunityType : uint8_t
{
    RA_TX_OPPORTUNITY_DO_NOTHING = 0,
    RA_TX_OPPORTUNITY_SLOTTED_ALOHA = 1,
    RA_TX_OPPORTUNITY_CRDSA = 2,
    RA_TX_OPPORTUNITY_ESSA = 3,
};

// Selects the active random-access algorithm, enabling the correct burst-generation path
enum class RandomAccessModel : uint8_t
{
    RA_MODEL_OFF = 0,
    RA_MODEL_SLOTTED_ALOHA = 1,
    RA_MODEL_CRDSA = 2,
    RA_MODEL_RCS2_SPECIFICATION = 3,
    RA_MODEL_MARSALA = 4,
    RA_MODEL_ESSA = 5
};

// Converts a CtrlMsgType enum to a human-readable string for logging and diagnostics
static const std::string GetCtrlMsgTypeName(CtrlMsgType type)
{
    std::string typeName;
    switch (type)
    {
        case CtrlMsgType::DUMMY_MSG:
            typeName =  "DUMMY_MSG";
            break;
        case CtrlMsgType::LOGON_CTRL_MSG:
            typeName =  "LOGON_CTRL_MSG";
            break;
        case CtrlMsgType::LOGON_RESPONSE_CTRL_MSG:
            typeName =  "LOGON_RESPONSE_CTRL_MSG";
            break;
        case CtrlMsgType::CAPACITY_REQUEST_CTRL_MSG:
            typeName =  "CAPACITY_REQUEST_CTRL_MSG";
            break;
        case CtrlMsgType::TBTP_CTRL_MSG:
            typeName =  "TBTP_CTRL_MSG";
            break;
        case CtrlMsgType::LOGOFF_CTRL_MSG:
            typeName =  "LOGOFF_CTRL_MSG";
            break;
        case CtrlMsgType::HEARTBEAT_CTRL_MSG:
            typeName =  "HEARTBEAT_CTRL_MSG";
            break;
        case CtrlMsgType::HANDOVER_CTRL_MSG:
            typeName =  "HANDOVER_CTRL_MSG";
            break;
        default:
            typeName =  "Invalid_control_msg";
            break;
    }
    return typeName;
}

// Converts a CapacityCategory enum to its canonical string name for log output
static const std::string GetCCName(CapacityCategory cc)
{
    switch (cc)
    {
        case CapacityCategory::DA_AVBDC:
        {
            return "DA_AVBDC";
            break;
        }
        case CapacityCategory::DA_RBDC:
        {
            return "DA_RBDC";
            break;
        }
        case CapacityCategory::DA_UNKNOWN:
        {
            return "DA_UNKNOWN";
            break;
        }
        case CapacityCategory::DA_VBDC:
        {
            return "DA_VBDC";
            break;
        }
        default:
        {
            return "Invalid_cc";
            break;
        }
    }
}

// Converts a FlowType enum to its string name for per-flow log annotations
static const std::string GetFlowTypeName(FlowType type)
{
    std::string typeName;
    switch (type)
    {
        case FlowType::CONTROL_FLOW:
            typeName = "CONTROL_FLOW";
            break;
        case FlowType::EF_FLOW:
            typeName = "EF_FLOW";
            break;
        case FlowType::AF_FLOW:
            typeName = "AF_FLOW";
            break;
        case FlowType::BE_FLOW:
            typeName = "BE_FLOW";
            break;
        default:
            typeName = "Invalid_flow_type";
            break;
    }
    return typeName;
}

// Converts a TagType enum to its string name so tag lists can be printed for debugging
static const std::string GetTagTypeName(TagType type)
{
    std::string typeName;
    switch (type)
    {
        case TagType::CTRL_MSG:
            typeName = "CTRL_MSG";
            break;
        case TagType::E2E_ADDRESS:
            typeName = "E2E_ADDRESS";
            break;
        case TagType::GND_STATION_ADDRESS:
            typeName = "GND_STATION_ADDRESS";
            break;
        case TagType::MAC_ADDRESS:
            typeName = "MAC_ADDRESS";
            break;
        case TagType::PACKET_ID:
            typeName = "PACKET_ID";
            break;
        case TagType::SEND_TIME:
            typeName = "SEND_TIME";
            break;
        case TagType::TRC:
            typeName = "TRC";
            break;
        default:
            typeName = "Invalid_flow_type";
            break;
    }
    return typeName;
}

// NOTE: ExecLinuxCmd() (popen/pclose shell exec) and RandVal() (chrono-seeded RNG)
// from the original enum.hpp are dropped here: both are only used by files that stay
// out of this embedded port (linkManagement, gwPhy, packet_tracer, utPhy, utMac,
// mobility models, utApp) — nothing in the kept NCC scheduling path calls them.

// Indicates how a UT is attaching to the satellite network (fresh logon, re-attach, or beam handover)
enum class SatConnectType
{
    INITIAL,
    RECONNECT,
    HANDOVER
};

}
