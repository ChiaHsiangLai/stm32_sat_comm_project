#include "Includes.hpp"

#include "controlMessage.hpp"
#include "SerializerUtils.hpp"
#include "frameConf.hpp"
#include "address.hpp"

namespace tron
{

void 
DummyMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.DummyMsg);
}

void
DummyMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.DummyMsg);
}

void 
LogonCtrlMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.logonMessage);
}

void
LogonCtrlMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.logonMessage);
}

void 
LogoffCtrlMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.logoffMessage);
}

void
LogoffCtrlMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.logoffMessage);
}

void 
LogonResponseCtrlMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::Write(buffer, static_cast<uint32_t>(data.logonRMessage.first)); // logon enable
    SerializerUtils::Write(buffer, static_cast<uint32_t>(data.logonRMessage.second)); // RA index
}

void 
LogonResponseCtrlMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    uint32_t logon_Enable, raIdx;
    SerializerUtils::Read(buffer, offset, logon_Enable);
    SerializerUtils::Read(buffer, offset, raIdx);
    SetRaChannel(logon_Enable,raIdx);
}

void
CapacityRequestCtrlMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    uint32_t size = static_cast<uint32_t>(data.CRMessage.size()); // the number of elements of map
    SerializerUtils::Write(buffer, size);
    for (const auto& it : data.CRMessage)
    {
        SerializerUtils::Write(buffer, it.first.first);                         // uint8_t RC index
        SerializerUtils::Write(buffer, static_cast<uint8_t>(it.first.second));  // CapacityCategory
        SerializerUtils::Write(buffer, it.second);
    }
}

void
CapacityRequestCtrlMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    uint32_t size; // the number of elements of map
    SerializerUtils::Read(buffer, offset, size);
    for (uint32_t i = 0; i < size; ++i)
    {
        RequestDescriptor_t key;
        // read the key <RC index, cc>
        uint8_t index, cc;
        SerializerUtils::Read(buffer, offset, index);
        SerializerUtils::Read(buffer, offset, cc);
        key = std::make_pair(index, static_cast<CapacityCategory>(cc));
        // read the value
        uint16_t value;
        SerializerUtils::Read(buffer, offset, value);
        data.CRMessage[key] = value;
    }
}

void
CapacityRequestCtrlMsg::CreateMsg(uint8_t rc, CapacityCategory cc, uint16_t val)
{
    RequestDescriptor_t key = std::make_pair(rc, static_cast<CapacityCategory>(cc));
    data.CRMessage[key] = val;
}

void
TbtpCtrlMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    uint32_t size = static_cast<uint32_t>(data.TbtpMessage.size()); // the UT num of time slot conf
    SerializerUtils::Write(buffer, size);
    for (const auto& it : data.TbtpMessage) // loop tbtp message map
    {
        SerializerUtils::WriteString(buffer, it.first); // ut addr
        // SerializerUtils::Write(buffer, static_cast<uint32_t>(std::get<0>(it.second))); // sf counter
        // SerializerUtils::Write(buffer, static_cast<uint32_t>(std::get<1>(it.second))); // frame id
        SerializerUtils::Write(buffer, static_cast<uint8_t>(std::get<0>(it.second))); // sf counter
        SerializerUtils::Write(buffer, static_cast<uint8_t>(std::get<1>(it.second))); // frame id
        SerializerUtils::Write(buffer, static_cast<uint32_t>(std::get<2>(it.second).first)); // ts count
        for (const auto& ts : std::get<2>(it.second).second)
        {
            // SerializerUtils::Write(buffer, static_cast<double>(ts->GetStartTime()));
            SerializerUtils::Write(buffer, static_cast<float>(ts->GetStartTime()));
            // SerializerUtils::Write(buffer, static_cast<uint32_t>(ts->GetWaveFormId()));
            SerializerUtils::Write(buffer, static_cast<uint8_t>(ts->GetWaveFormId()));
            SerializerUtils::Write(buffer, static_cast<uint16_t>(ts->GetCarrierId()));
            SerializerUtils::Write(buffer, static_cast<uint8_t>(ts->GetRcIndex()));
            SerializerUtils::Write(buffer, static_cast<uint8_t>(ts->GetSlotType()));
        }
    }
}
        
void
TbtpCtrlMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    uint32_t size; // the UT num of time slot conf
    SerializerUtils::Read(buffer, offset, size);
    for (uint32_t i = 0; i < size; ++i)
    {
        std::string utAddr;
        SerializerUtils::ReadString(buffer, offset, utAddr);
        // uint32_t sfCounter;
        uint8_t sfCounter, frameID;
        SerializerUtils::Read(buffer, offset, sfCounter);
        SerializerUtils::Read(buffer, offset, frameID);
        uint32_t tsCount;
        SerializerUtils::Read(buffer, offset, tsCount);
        
        DaTimeSlotConfContainer_t timeSlots;
        for (uint32_t j = 0; j < tsCount; j++)
        {
            // double startTime;
            float startTime;
            SerializerUtils::Read(buffer, offset, startTime);
            // uint32_t wfID;
            uint8_t wfID;
            SerializerUtils::Read(buffer, offset, wfID);
            uint16_t carriID;
            SerializerUtils::Read(buffer, offset, carriID);
            uint8_t rcIdx, slotType;
            SerializerUtils::Read(buffer, offset, rcIdx);
            SerializerUtils::Read(buffer, offset, slotType);
            TimeSlotConf* tsconf = new TimeSlotConf(startTime,wfID,carriID,TimeSlotConf::SatTimeSlotType_t(slotType));
            tsconf->SetRcIndex(rcIdx);
            timeSlots.push_back(tsconf);
        }
        data.TbtpMessage[utAddr] = std::make_tuple(sfCounter,frameID,std::make_pair(tsCount,timeSlots));
        SetSfCounter(sfCounter);
    }
}

void
TbtpCtrlMsg::SetDaTimeslot(Address utID, uint32_t frameID, TimeSlotConf* tsconf)
{
    DaTimeSlotMap_t::iterator it = data.TbtpMessage.find(utID.GetAddressVal());

    if (it == data.TbtpMessage.end())
    {
        std::pair<DaTimeSlotMap_t::iterator, bool> result = data.TbtpMessage.insert(std::make_pair(utID.GetAddressVal(), DaTimeSlotInfoItem_t()));

        if (result.second)
        {
            it = result.first;
        }
        else
        {
            std::cout << "Cannot insert slot to container!!!\n";
        }
    }

    // store time slot info to user specific container
    std::get<0>(it->second) = m_superframeCounter;
    std::get<1>(it->second) = frameID;
    std::get<2>(it->second).second.push_back(tsconf);
    uint32_t tsCount = std::get<2>(it->second).second.size();
    std::get<2>(it->second).first = tsCount;
}

uint32_t
TbtpCtrlMsg::GetTotalDaTsNum()
{
    uint32_t tsNum = 0;
    for (auto [utAddr, daTsInfo]: data.TbtpMessage)
    {
        auto tsConfs = std::get<2>(daTsInfo);
        tsNum += tsConfs.first;
    }
    return tsNum;
}

void 
HeartbeatMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.HeartbeatMsg);
}

void
HeartbeatMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.HeartbeatMsg);
}

void 
HandoverMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.handoverMessage);
}

void
HandoverMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.handoverMessage);
}

void 
DisconnectMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.disconnectMessage);
}

void
DisconnectMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.disconnectMessage);
}

void 
HandoverNotificationMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    SerializerUtils::WriteString(buffer, data.handoverNotificationMsg);
}

void
HandoverNotificationMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    SerializerUtils::ReadString(buffer, offset, data.handoverNotificationMsg);
}

}