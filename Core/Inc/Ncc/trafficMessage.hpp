#pragma once
#include "Includes.hpp"

#include "enum.hpp"

namespace tron
{
    // Carries a user-plane payload string through the satellite link, classified by traffic class
    class TrafficMsg
    {
        public:

            // Holds the raw application string that represents a user data payload
            struct Data
            {
                std::string TrafficMsg = "I am user !!";
            };

            // Returns the traffic-class type so the scheduler can apply the correct QoS policy
            TcMsgType GetTcMsgType() const
            {
                return type;
            }

            // Serializes the traffic message into a byte vector for socket transmission
            void Serialize(std::vector<uint8_t>& buffer) const;

            // Reconstructs the traffic message from a byte vector at the given offset
            void Deserialize(const std::vector<uint8_t>& buffer, size_t& offset);

            // Returns a pointer to the payload data struct so callers can read the user string
            Data* GetData()
            {
                return &data;
            }

            // Overwrites the payload string, allowing the sender to inject arbitrary user content
            void WriteMsg(std::string msg)
            {
                data.TrafficMsg = msg;
            }

    private:

        TcMsgType type = TcMsgType::BEST_EFFORT; // QoS class; defaults to best-effort for all user traffic
        Data data;                                // the actual user-plane payload carried by this message

    };

}
