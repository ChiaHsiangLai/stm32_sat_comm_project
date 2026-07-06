#include "Includes.hpp"

#include "enum.hpp"
#include "address.hpp"

namespace tron
{

Address::Address() :
m_address(),
m_addressType(),
m_addressLen()
{
}

Address::Address(std::string addr,AddressType type,uint8_t len) :
m_address(addr),
m_addressType(type),
m_addressLen(len)
{
}

std::string
Address::GetAddressVal()
{
    return m_address;
}

AddressType
Address::GetAddressType()
{
    return m_addressType;
}

}