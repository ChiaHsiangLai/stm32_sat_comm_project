#pragma once
#include "Includes.hpp"

#include "enum.hpp"

namespace tron
{

// Converts a dotted-decimal IPv4 string to a host-byte-order uint32 for compact storage.
// Reimplemented without <arpa/inet.h> (unavailable bare-metal); unused anywhere in the
// codebase today, kept only for API compatibility.
inline uint32_t IpToUint32(const std::string& ip)
{
    unsigned a = 0, b = 0, c = 0, d = 0;
    std::sscanf(ip.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d);
    return (a << 24) | (b << 16) | (c << 8) | d;
}

// Converts a host-byte-order uint32 back to a dotted-decimal string for display and map lookups.
inline std::string Uint32ToIp(uint32_t ip)
{
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u",
        (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
    return std::string(buf);
}

// Abstract base for all per-packet metadata tags; subclasses carry typed data through the pipeline
class Tag
{
    public:

        // Returns the enum discriminator so callers can identify the tag type without dynamic_cast
        virtual TagType GetTagType() const = 0;
        // Appends the tag's fields to buffer so the packet can be sent over a socket
        virtual void Serialize(std::vector<uint8_t>& buffer) const = 0;
        // Reads the tag's fields from buffer at the current offset, advancing offset past the tag
        virtual void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) = 0;
        virtual ~Tag() {}
};

// Tag that identifies which control-plane message class is carried in the packet payload
class CtrlMsgTag : public Tag
{

    public:

        // Returns CTRL_MSG so the tag dispatcher routes this packet to control-plane handling
        TagType GetTagType() const override
        {
            return TagType::CTRL_MSG;
        }

        // Records which CtrlMsgType subclass is serialized in the packet body
        void SetMsgType(CtrlMsgType type)
        {
            msgType = type;
        }

        // Returns the stored control message type so the receiver knows how to deserialize the body
        CtrlMsgType GetMsgType()
        {
            return msgType;
        }

        // Appends the msgType discriminator to buffer for wire encoding
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Reads the msgType discriminator from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        CtrlMsgType msgType; // the specific control message sub-type this packet carries

};

// Intermediate base for tags that carry a source/destination address pair (e.g. E2E or MAC layer)
class AddrTag : public Tag
{
    public:

        // Default constructor for deserialization use
        AddrTag(){}

        // Initializes the tag by converting the IP strings to compact uint32 form
        AddrTag(std::string srcAddr, std::string dstAddr, AddressType type) :
        m_addrType(type),
        m_srcAddress(IpToUint32(srcAddr)),
        m_dstAddress(IpToUint32(dstAddr))
        {}

        // Pure virtual so each concrete subclass reports its own TagType discriminator
        virtual TagType GetTagType() const = 0;

        // Returns the address family so serialization chooses the correct byte layout
        AddressType GetAddrType()
        {
            return m_addrType;
        }

        // Returns the source address as a dotted-decimal string for logging and routing lookups
        std::string GetSourceAddrVal() const
        {
            return Uint32ToIp(m_srcAddress);
        }

        // Returns the destination address as a dotted-decimal string for forwarding decisions
        std::string GetDestinationAddrVal() const
        {
            return Uint32ToIp(m_dstAddress);
        }

        // Returns the byte length of the source address string, used when building serialized headers
        uint8_t GetSrcAddrLen() const { return static_cast<uint8_t>(GetSourceAddrVal().size()); }
        // Returns the byte length of the destination address string, used when building serialized headers
        uint8_t GetDstAddrLen() const { return static_cast<uint8_t>(GetDestinationAddrVal().size()); }

        // Overwrites the source address with a new IP string (e.g. after NAT or address rewrite)
        void SetSourceAddrVal(std::string srcAddr)
        {
            m_srcAddress = IpToUint32(srcAddr);
        }

        // Encodes address type, source, and destination into buffer for transport
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Decodes address type, source, and destination from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        AddressType m_addrType;  // address family (e.g. MAC48), governs serialization format
        uint32_t m_srcAddress;   // source IP stored as host-byte-order uint32 for compact comparison
        uint32_t m_dstAddress;   // destination IP stored as host-byte-order uint32 for compact comparison
};

// Tag carrying the end-to-end (application-layer) source and destination addresses
class E2EAddressTag : public AddrTag
{
    public:

        // Default constructor for deserialization
        E2EAddressTag(){}

        // Constructs an E2E address tag from dotted-decimal IP strings and address family
        E2EAddressTag(std::string srcAddr, std::string dstAddr, AddressType addrType)
            : AddrTag(srcAddr, dstAddr, addrType)
        {
        }

        // Returns E2E_ADDRESS so the tag dispatcher knows this is an application-layer address pair
        TagType GetTagType() const override
        {
            return TagType::E2E_ADDRESS;
        }
};

// Tag carrying the link-layer (MAC) source and destination addresses for satellite hop forwarding
class MacAddressTag : public AddrTag
{
    public:

        // Default constructor for deserialization
        MacAddressTag(){}

        // Constructs a MAC address tag from dotted-decimal IP strings and address family
        MacAddressTag(std::string srcAddr, std::string dstAddr, AddressType addrType)
            : AddrTag(srcAddr, dstAddr, addrType)
        {
        }

        // Returns MAC_ADDRESS so forwarding logic distinguishes this from the E2E address tag
        TagType GetTagType() const override
        {
            return TagType::MAC_ADDRESS;
        }
};

// Tag that records the serving gateway (ground station) address so UTs can route return-link frames correctly
class GroundStationTag : public Tag
{
    public:

        // Default constructor for deserialization
        GroundStationTag(){}

        // Initializes the tag with the GW's IP string and address family
        GroundStationTag(std::string gwAddr, AddressType type) :
        m_addrType(type),
        m_gwAddress(IpToUint32(gwAddr))
        {}

        // Returns GND_STATION_ADDRESS so handlers can look up the serving GW without parsing the body
        TagType GetTagType() const override
        {
            return TagType::GND_STATION_ADDRESS;
        }

        // Returns the address family so serialization uses the right format
        AddressType GetAddrType()
        {
            return m_addrType;
        }

        // Returns the GW address as a dotted-decimal string for routing table lookups
        std::string GetSourceAddrVal() const
        {
            return Uint32ToIp(m_gwAddress);
        }

        // Encodes address type and GW address into buffer for wire transport
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Decodes address type and GW address from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        AddressType m_addrType; // address family used for the GW address
        uint32_t m_gwAddress;   // GW IP stored as host-byte-order uint32 for fast comparison
};

// Tag carrying the traffic class (TRC) type so the scheduler can apply per-flow QoS policies
class TrcTag : public Tag
{
    public:

        // Default constructor for deserialization
        TrcTag(){};

        // Returns TRC so the QoS scheduler identifies this as a traffic-class annotation
        TagType GetTagType() const override
        {
            return TagType::TRC;
        }

        // Sets the traffic-class message type that governs scheduling priority
        void SetMsgType(TcMsgType type)
        {
            msgType = type;
        }

        // Returns the stored traffic-class type for scheduler inspection
        TcMsgType GetMsgType()
        {
            return msgType;
        }

        // Encodes the traffic-class type into buffer for transport
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Decodes the traffic-class type from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        TcMsgType msgType; // traffic-class category that drives per-queue scheduling behavior

};

// Tag that stamps a globally unique packet identifier onto each packet for loss tracking and reordering detection
class PacketIdTag : public Tag
{

    public:

        // Default constructor for deserialization
        PacketIdTag(){};

        // Returns PACKET_ID so statistics collectors can retrieve this tag efficiently
        TagType GetTagType() const override
        {
            return TagType::PACKET_ID;
        }

        // Assigns the unique identifier to this packet, set once at the injection point
        void SetPktID(uint32_t id)
        {
            pktId = id;
        }

        // Returns the packet's unique identifier for sequence-number-based loss and reorder analysis
        uint32_t GetPktID()
        {
            return pktId;
        }

        // Encodes the packet ID into buffer for wire transport
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Decodes the packet ID from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        uint32_t pktId; // monotonically assigned identifier used to detect loss and measure delay

};

// Tag that records the simulation timestamp at which the packet was injected, enabling end-to-end delay measurement
class SendTimeTag : public Tag
{

    public:

        // Default constructor for deserialization
        SendTimeTag(){};

        // Returns SEND_TIME so delay-measurement code can locate this tag without iterating all tags
        TagType GetTagType() const override
        {
            return TagType::SEND_TIME;
        }

        // Stores the injection timestamp so the receiver can compute one-way delay
        void SetTime(double time)
        {
            m_sendTime = time;
        }

        // Returns the recorded send timestamp in simulation seconds
        double GetTime()
        {
            return m_sendTime;
        }

        // Encodes the send timestamp into buffer for wire transport
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Decodes the send timestamp from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        double m_sendTime; // simulation time (seconds) when the packet was first enqueued by the sender

};

// Carries per-segment reassembly metadata so the receiver can reconstruct the original
// UDP datagram from fixed-size chunks sent over the satellite link.
class SegmentTag : public Tag
{
    public:

        SegmentTag() {}
        SegmentTag(uint32_t datagramId, uint16_t segIndex, uint16_t totalSegs, uint32_t datagramTotalBytes = 0)
            : m_datagramId(datagramId), m_segIndex(segIndex), m_totalSegs(totalSegs),
              m_datagramTotalBytes(datagramTotalBytes) {}

        TagType GetTagType() const override { return TagType::SEGMENT; }

        uint32_t GetDatagramId()         const { return m_datagramId; }
        uint16_t GetSegIndex()           const { return m_segIndex; }
        uint16_t GetTotalSegs()          const { return m_totalSegs; }
        uint32_t GetDatagramTotalBytes() const { return m_datagramTotalBytes; }

        void Serialize(std::vector<uint8_t>& buffer) const override;
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

    private:

        uint32_t m_datagramId          = 0; // monotonically increasing ID per original UDP datagram
        uint16_t m_segIndex            = 0; // 0-based index of this segment within the datagram
        uint16_t m_totalSegs           = 1; // total number of segments the datagram was split into
        uint32_t m_datagramTotalBytes  = 0; // original unpadded datagram size; used to trim padding after reassembly
};

}
