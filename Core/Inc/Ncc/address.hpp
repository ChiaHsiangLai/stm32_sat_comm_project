#pragma once
#include "Includes.hpp"

#include "enum.hpp"

namespace tron
{

class Address
{
   public:

        // Strict-weak-ordering comparator so Address can be used as a std::map key
        struct AddressCompare
        {
            // Returns true if a sorts before b, comparing type then length then value lexicographically
            bool operator()(const Address& a, const Address& b) const
            {
                if (a.m_addressType < b.m_addressType)
                {
                    return true;
                }
                else if (a.m_addressType > b.m_addressType)
                {
                    return false;
                }

                if (a.m_addressLen < b.m_addressLen)
                {
                    return true;
                }
                else if (a.m_addressLen > b.m_addressLen)
                {
                    return false;
                }

                if (a.m_address < b.m_address)
                {
                    return true;
                }
                else if (a.m_address > b.m_address)
                {
                    return false;
                }

                return false;
            }
        };

        // Constructs a default (empty) address
        Address();

        // Constructs an address with an explicit string value, address family type, and byte length
        Address(std::string addr,AddressType type,uint8_t len);

        // Returns the raw address string (e.g. dotted-decimal IP)
        std::string GetAddressVal();

        // Returns the address family type (e.g. MAC48) so callers can dispatch on format
        AddressType GetAddressType();

    private:

        std::string m_address;    // human-readable address string (e.g. "10.0.1.1")
        AddressType m_addressType; // address family enum, determines how m_address is interpreted
        uint8_t m_addressLen;      // byte length of the address, used during serialization

};

}
