#pragma once
#include "Includes.hpp"

#include "packetTag.hpp"
#include "controlMessage.hpp"
#include "trafficMessage.hpp"

namespace tron
{

class Packet
{
    public:

        // Initializes an empty packet with zero payload size
        Packet():
        m_sizeInBytes(0)
        {};

        // Attaches a metadata tag to the packet so downstream layers can inspect it without parsing the payload
        void AddTag(std::unique_ptr<Tag> tag);

        // Serializes a control message into msgBuffer so it travels with the packet across the link
        void AddMsg(const CtrlMsg& msg);

        // Serializes a user-plane traffic message into msgBuffer for delivery to the far end
        void AddTcMsg(const TrafficMsg& msg);

        // Flattens the full packet (tags + payload buffer) into a byte vector for socket transmission
        void Serialize(std::vector<uint8_t>& outBuf);

        // Reconstructs tags and payload from a received byte vector; returns false on format error
        bool Deserialize(const std::vector<uint8_t>& inBuf);

        // Deserializes msgBuffer into the requested message type T and returns a heap-allocated instance
        template<typename T>
        T* GetMsg() {
            T* msg = new T();
            size_t offset = 0;
            msg->Deserialize(msgBuffer, offset);
            return msg;
        }

        // Searches the tag list and returns a non-owning pointer to the first tag matching type T, or nullptr
        template<typename T>
        T* PeekTag() {
            for (const auto& tag : tags) {
                if (tag->GetTagType() == T().GetTagType()) {
                    return static_cast<T*>(tag.get());
                }
            }
            return nullptr;
        }

        // Returns the total wire size of the packet in bytes, including header and payload overhead
        uint32_t GetPktSizeBytes();

        // Returns the application payload size in bytes, excluding tag/header overhead
        uint32_t GetPayloadSizeBytes();

        // Records the time this packet was enqueued into an LLC Queue (for queueing-delay measurement)
        void SetEnqueueTime(double time) { m_enqueueTime = time; }

        // Returns the time this packet was enqueued into an LLC Queue
        double GetEnqueueTime() const { return m_enqueueTime; }

    private:

        std::vector<std::unique_ptr<Tag>> tags; // ordered list of metadata tags attached to this packet
        std::vector<uint8_t> msgBuffer; // serialized buffer holding the control or traffic message body
        uint32_t m_sizeInBytes; // total packet size in bytes, updated when a message is added
        double m_enqueueTime = 0.0; // in-memory only (not serialized): LLC Queue enqueue time, for queueing-delay stats

};

}
