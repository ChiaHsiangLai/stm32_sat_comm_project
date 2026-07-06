#pragma once
#include "Includes.hpp"

namespace SerializerUtils
{
    // Appends a trivially-copyable value to buffer as raw bytes, enabling portable binary serialization
    template<typename T>
    void Write(std::vector<uint8_t>& buffer, const T& value)
    {
        static_assert(std::is_trivially_copyable<T>::value, "Only trivially copyable types supported.");
        const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&value);
        buffer.insert(buffer.end(), ptr, ptr + sizeof(T));
    }

    // Copies sizeof(T) bytes from buffer at offset into value, then advances offset to prevent double-reads
    template<typename T>
    void Read(const std::vector<uint8_t>& buffer, size_t& offset, T& value)
    {
        static_assert(std::is_trivially_copyable<T>::value, "Only trivially copyable types supported.");
        if (offset + sizeof(T) > buffer.size()) {
            throw std::runtime_error("Buffer underflow");
        }
        std::memcpy(&value, buffer.data() + offset, sizeof(T));
        offset += sizeof(T);
    }

    // Serializes a std::string by writing a 4-byte length prefix followed by the raw character bytes
    inline void WriteString(std::vector<uint8_t>& buffer, const std::string& str)
    {
        uint32_t len = static_cast<uint32_t>(str.size());
        Write(buffer, len);
        buffer.insert(buffer.end(), str.begin(), str.end());
    }

    // Deserializes a length-prefixed string from buffer at offset, advancing offset past the string bytes
    inline void ReadString(const std::vector<uint8_t>& buffer, size_t& offset, std::string& str)
    {
        uint32_t len;
        Read(buffer, offset, len);
        if (offset + len > buffer.size()) throw std::runtime_error("String out of bounds");
        str = std::string(buffer.begin() + offset, buffer.begin() + offset + len);
        offset += len;
    }

} // namespace SerializerUtils
