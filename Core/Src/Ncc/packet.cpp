#include "Includes.hpp"

#include "packet.hpp"
#include "enum.hpp"
#include "SerializerUtils.hpp"
#include "controlMessage.hpp"
#include "packetTag.hpp"
#include "trafficMessage.hpp"

namespace tron
{

void
Packet::AddTag(std::unique_ptr<Tag> tag)
{
    tags.push_back(std::move(tag));
}

void
Packet::AddMsg(const CtrlMsg& msg)
{
    msg.Serialize(msgBuffer);
}

void
Packet::AddTcMsg(const TrafficMsg& msg)
{
    msg.Serialize(msgBuffer);
}

void
Packet::Serialize(std::vector<uint8_t>& outBuf)
{
    SerializerUtils::Write(outBuf, static_cast<uint32_t>(tags.size()));

    for (const auto& tag : tags)
    {
        tag->Serialize(outBuf);
    }

    SerializerUtils::Write(outBuf, static_cast<uint32_t>(msgBuffer.size()));
    outBuf.insert(outBuf.end(), msgBuffer.begin(), msgBuffer.end());
}

bool
Packet::Deserialize(const std::vector<uint8_t>& inBuf)
{
    size_t offset = 0;
    uint32_t tagCount;
    SerializerUtils::Read(inBuf, offset, tagCount);

    for (uint32_t i = 0; i < tagCount; ++i)
    {
        TagType tagType;
        std::memcpy(&tagType, &inBuf[offset], sizeof(uint32_t));

        std::unique_ptr<Tag> tag;
        if (tagType == TagType::CTRL_MSG) tag = std::make_unique<CtrlMsgTag>();
        else if (tagType == TagType::E2E_ADDRESS) tag = std::make_unique<E2EAddressTag>();
        else if (tagType == TagType::MAC_ADDRESS) tag = std::make_unique<MacAddressTag>();
        else if (tagType == TagType::GND_STATION_ADDRESS) tag = std::make_unique<GroundStationTag>();
        else if (tagType == TagType::TRC) tag = std::make_unique<TrcTag>();
        else if (tagType == TagType::PACKET_ID) tag = std::make_unique<PacketIdTag>();
        else if (tagType == TagType::SEND_TIME) tag = std::make_unique<SendTimeTag>();
        else if (tagType == TagType::SEGMENT)   tag = std::make_unique<SegmentTag>();
        // else throw std::runtime_error("Unknown tag type");
        else {std::cout << "Unknown tag type.\n"; return false;}

        // std::cout << "Deserialize tag " << GetTagTypeName(tagType) << ".\n";

        tag->Deserialize(inBuf, offset);
        tags.push_back(std::move(tag));
    }
    // std::cout << "\n";

    uint32_t msgSize;
    SerializerUtils::Read(inBuf, offset, msgSize);
    if (offset + msgSize > inBuf.size()) {
        // throw std::runtime_error("Message buffer overflow");
        std::cout << "Message buffer overflow.\n"; return false;
    }

    msgBuffer.assign(inBuf.begin() + offset, inBuf.begin() + offset + msgSize);
    m_sizeInBytes = static_cast<uint32_t>(offset + msgSize); // actual consumed bytes, not total input

    return true;
}

uint32_t
Packet::GetPktSizeBytes()
{
    if (m_sizeInBytes > 0) return m_sizeInBytes;
    std::vector<uint8_t> buf;
    Serialize(buf);
    return static_cast<uint32_t>(buf.size());
}

uint32_t
Packet::GetPayloadSizeBytes()
{
    return static_cast<uint32_t>(msgBuffer.size());
}

}