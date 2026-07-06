#include "Includes.hpp"

#include "trafficMessage.hpp"
#include "SerializerUtils.hpp"

namespace tron
{

void
TrafficMsg::Serialize(std::vector<uint8_t>& buffer) const
{
    buffer.insert(buffer.end(), data.TrafficMsg.begin(), data.TrafficMsg.end());
}

void
TrafficMsg::Deserialize(const std::vector<uint8_t>& buffer, size_t& offset)
{
    data.TrafficMsg = std::string(buffer.begin() + offset, buffer.end());
    offset = buffer.size();
}

}