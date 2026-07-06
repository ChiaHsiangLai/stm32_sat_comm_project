#pragma once
#include "Includes.hpp"

#include "enum.hpp"
#include "address.hpp"

namespace tron
{

class TimeSlotConf;

// Abstract base for all satellite control-plane messages; subclasses implement per-type serialization
class CtrlMsg
{
    public:

        virtual ~CtrlMsg() = default;

        // Returns the enum discriminator so receivers can instantiate the correct subclass for deserialization
        virtual CtrlMsgType GetCtrlMsgType() const = 0;

        // Appends the message fields to buffer for transmission over the satellite link
        virtual void Serialize(std::vector<uint8_t>& buffer) const = 0;
        // Reads the message fields from buffer at the current offset, advancing offset past the message
        virtual void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) = 0;
};

// Placeholder control message used for testing and pipeline validation without meaningful semantics
class DummyMsg : public CtrlMsg
{
    public:

        // Holds the fixed dummy string that confirms end-to-end control-path reachability
        struct Data
        {
            std::string DummyMsg = "Dummy packet !!";
        };

        // Returns DUMMY_MSG so the receiver recognises this as a no-op control packet
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the dummy string into buffer for wire transmission
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the dummy string from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can inspect or modify the dummy string
        Data* GetData()
        {
            return &data;
        }

    private:

        CtrlMsgType type = CtrlMsgType::DUMMY_MSG; // fixed type tag so the receiver routes this message correctly
        Data data;                                  // the dummy payload; content is irrelevant beyond confirming delivery
};

// Sent by a UT to the NCC to initiate the registration procedure and obtain a time-slot assignment
class LogonCtrlMsg : public CtrlMsg
{
    public:

        // Holds the logon greeting string sent to the NCC during initial UT registration
        struct Data
        {
            std::string logonMessage = "Hi NCC !!";
        };

        // Returns LOGON_CTRL_MSG so the NCC identifies this as the start of the logon procedure
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the logon message into buffer for transmission to the NCC
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the logon message from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can read the logon greeting
        Data* GetData()
        {
            return &data;
        }

    private:

        CtrlMsgType type = CtrlMsgType::LOGON_CTRL_MSG; // type tag ensuring correct NCC-side dispatch
        Data data;                                        // logon greeting payload sent toward the NCC
};

// Sent by a UT to the NCC to gracefully terminate its satellite session and release allocated resources
class LogoffCtrlMsg : public CtrlMsg
{
    public:

        // Holds the optional reason string accompanying the logoff request
        struct Data
        {
            std::string logoffMessage;
        };

        // Returns LOGOFF_CTRL_MSG so the NCC knows to release the UT's allocated resources
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the logoff message into buffer for transmission to the NCC
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the logoff message from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can read the logoff reason
        Data* GetData()
        {
            return &data;
        }

        // Sets the logoff reason string so the NCC can log why the UT terminated its session
        void SetLogOffMsg(std::string msg)
        {
            data.logoffMessage = msg;
        }

    private:

        CtrlMsgType type = CtrlMsgType::LOGOFF_CTRL_MSG; // type tag ensuring correct NCC-side dispatch
        Data data;                                         // optional reason string for the logoff event
};

// Sent by the NCC to a UT in response to a logon request, granting or denying access and providing the RA channel
class LogonResponseCtrlMsg : public CtrlMsg
{
    public:

        typedef std::pair<bool, uint32_t> LogonResponseDescriptor_t; // <logon enable, raChannel>

        // Holds the logon-approval flag and the random-access channel number assigned to the UT
        struct Data
        {
            LogonResponseDescriptor_t logonRMessage;
        };

        // Returns LOGON_RESPONSE_CTRL_MSG so the UT knows this is the NCC's reply to its logon
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the logon response into buffer for transmission to the UT
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the logon response from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can read the approval flag and RA channel
        Data* GetData()
        {
            return &data;
        }

        // Stores the NCC's decision and the RA channel so the UT knows where to send capacity requests
        void SetRaChannel(bool logonEnable, uint32_t raChannel)
        {
            m_raChannel = raChannel;
            data.logonRMessage = std::make_pair(logonEnable,raChannel);
        }

    private:

        CtrlMsgType type = CtrlMsgType::LOGON_RESPONSE_CTRL_MSG; // type tag ensuring the UT dispatches this as a logon reply
        Data data;       // logon approval flag and assigned RA channel index
        uint32_t m_raChannel; // cached RA channel value for convenience access without unpacking the pair
};

// Sent by a UT to the NCC to request additional return-link capacity using DAMA (RBDC/VBDC/AVBDC)
class CapacityRequestCtrlMsg : public CtrlMsg
{
    public:

        typedef std::pair<uint8_t, CapacityCategory> RequestDescriptor_t; // <RC_index, CC>
        typedef std::map<RequestDescriptor_t, uint16_t> RequestContainer_t; // <<RC_index, CC>, value>

        // Holds the map of per-RC, per-category capacity request values sent to the NCC
        struct Data
        {
            RequestContainer_t CRMessage;
        };

        // Returns CAPACITY_REQUEST_CTRL_MSG so the NCC scheduler processes this as a DAMA CR
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the entire CR map into buffer for transmission to the NCC
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the CR map from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the CR map struct so callers can iterate requested allocations
        Data* GetData()
        {
            return &data;
        }

        // Inserts or updates a capacity request entry for a given RC index and capacity category
        void CreateMsg(uint8_t rc, CapacityCategory cc, uint16_t val);

    private:

        CtrlMsgType type = CtrlMsgType::CAPACITY_REQUEST_CTRL_MSG; // type tag ensuring NCC-side DAMA scheduler dispatch
        Data data; // map of (RC index, capacity category) -> requested value in kbps or slots
};

// Sent by the NCC to all UTs to announce their allocated return-link time slots for the next superframe
class TbtpCtrlMsg : public CtrlMsg
{
    public:

        // Default constructor; superframe counter initialized before transmission
        TbtpCtrlMsg(){};

        typedef std::vector<TimeSlotConf*> DaTimeSlotConfContainer_t;
        typedef std::pair<uint32_t, DaTimeSlotConfContainer_t> DaTimeSlotConfs_t; // <ts count, ts confs>
        typedef std::tuple<uint32_t, uint32_t, DaTimeSlotConfs_t> DaTimeSlotInfoItem_t; // <superframe count, frame ID, DaTimeSlotConfs_t>
        typedef std::map<std::string, DaTimeSlotInfoItem_t> DaTimeSlotMap_t; // < UT address val, < superframe count, frame ID, < ts num, <ts1, ts2, ....> > > >

        // Holds the per-UT time-slot assignment map for the announced superframe
        struct Data
        {
            DaTimeSlotMap_t TbtpMessage;
        };

        // Returns TBTP_CTRL_MSG so UTs parse this as a time-slot assignment broadcast
        CtrlMsgType GetCtrlMsgType() const override
        {
            return m_type;
        }

        // Serializes the TBTP map and superframe counter into buffer for broadcast
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the TBTP map and superframe counter from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the TBTP data struct so callers can iterate per-UT slot assignments
        Data* GetData()
        {
            return &data;
        }

        // Returns the approximate wire size of the TBTP payload in bytes (used for capacity planning)
        uint32_t GetMsgSizeInBytes()
        {
            return sizeof(data.TbtpMessage);
        }

        // Records which superframe this TBTP covers so UTs can synchronize their transmission timing
        void SetSfCounter(uint32_t counter)
        {
            m_superframeCounter = counter;
        }

        // Returns the superframe sequence number associated with this TBTP assignment
        uint32_t GetSfCounter()
        {
            return m_superframeCounter;
        }

        // Adds a time-slot configuration for a specific UT and frame, building the assignment map incrementally
        void SetDaTimeslot(Address utID, uint32_t frameID, TimeSlotConf* tsconf);

        // Returns the full time-slot assignment tuple for the requested UT address string
        DaTimeSlotInfoItem_t GetDaTimeslots(std::string utID)
        {
            return data.TbtpMessage[utID];
        }

        // Returns the total number of DA time slots across all UTs in this TBTP, for logging purposes
        uint32_t GetTotalDaTsNum();

    private:

        CtrlMsgType m_type = CtrlMsgType::TBTP_CTRL_MSG; // type tag ensuring UTs dispatch this as a slot assignment
        Data data;                    // per-UT slot assignment map for the announced superframe
        uint32_t m_superframeCounter; // identifies which superframe these time-slot assignments apply to
};

// Sent periodically by the NCC (or GW) to confirm the control channel is alive
class HeartbeatMsg : public CtrlMsg
{
    public:

        // Holds the fixed liveness string transmitted in each heartbeat
        struct Data
        {
            std::string HeartbeatMsg = "I am alive !!";
        };

        // Returns HEARTBEAT_CTRL_MSG so receivers can reset their keep-alive watchdog timers
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the heartbeat string into buffer for transmission
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the heartbeat string from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can inspect the liveness string
        Data* GetData()
        {
            return &data;
        }

    private:

        CtrlMsgType type = CtrlMsgType::HEARTBEAT_CTRL_MSG; // type tag so receivers update their liveness state
        Data data;                                            // liveness string confirming the sender is still active
};

// Sent by the NCC to instruct a UT to switch to a different satellite beam or gateway
class HandoverMsg : public CtrlMsg
{
    public:

        // Holds the target satellite IP string that the UT should connect to after handover
        struct Data
        {
            std::string handoverMessage;
        };

        // Returns HANDOVER_CTRL_MSG so the UT triggers its beam-switching procedure
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the handover target address into buffer for transmission to the UT
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the handover target address from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can read the target satellite IP
        Data* GetData()
        {
            return &data;
        }

        // Records the target satellite IP so the UT knows which beam to associate with after handover
        void SetHoMsg(std::string satIp)
        {
            data.handoverMessage = satIp;
        }

    private:

        CtrlMsgType type = CtrlMsgType::HANDOVER_CTRL_MSG; // type tag ensuring the UT starts its handover procedure
        Data data;                                           // target satellite IP the UT must connect to
};

// Sent to forcefully terminate a UT's session, for example when the NCC detects an unrecoverable error
class DisconnectMsg : public CtrlMsg
{
    public:

        // Holds the IP string of the device being disconnected, used for logging and cleanup
        struct Data
        {
            std::string disconnectMessage;
        };

        // Returns DISCONNECT_CTRL_MSG so the UT tears down its session immediately
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the disconnect message into buffer for transmission
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the disconnect message from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can read the target device IP
        Data* GetData()
        {
            return &data;
        }

        // Sets the IP of the device to be disconnected so the receiver knows which session to tear down
        void SetDiscMsg(std::string devIp)
        {
            data.disconnectMessage = devIp;
        }

    private:

        CtrlMsgType type = CtrlMsgType::DISCONNECT_CTRL_MSG; // type tag ensuring the receiving node tears down the named session
        Data data;                                             // IP of the device whose session should be terminated
};

// Sent by the source GW to the target GW to confirm that a UT's handover has completed
class HandoverNotificationMsg : public CtrlMsg
{
    public:

        // Holds the IP of the device that completed handover, so the target GW can prepare its state
        struct Data
        {
            std::string handoverNotificationMsg;
        };

        // Returns HANDOVER_NOTIFICATION_CTRL_MSG so the target GW updates its UT association table
        CtrlMsgType GetCtrlMsgType() const override
        {
            return type;
        }

        // Serializes the handover notification into buffer for transmission to the target GW
        void Serialize(std::vector<uint8_t>& buffer) const override;

        // Deserializes the handover notification from buffer, advancing offset
        void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset) override;

        // Returns a pointer to the payload struct so callers can read the device IP that handed over
        Data* GetData()
        {
            return &data;
        }

        // Records the device IP so the target GW knows which UT has just arrived in its beam
        void SetHoNotificationMsg(std::string devIp)
        {
            data.handoverNotificationMsg = devIp;
        }

    private:

        CtrlMsgType type = CtrlMsgType::HANDOVER_NOTIFICATION_CTRL_MSG; // type tag so the target GW processes this as a handover completion notice
        Data data; // IP of the UT that completed handover and is now served by the target GW
};

}
