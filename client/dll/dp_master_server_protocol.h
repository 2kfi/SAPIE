#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

// DP / id Tech master-server wire helpers.
//
// These helpers intentionally cover only the game-server registration side:
// heartbeat -> getinfo challenge -> infoResponse. Server-list discovery
// (getservers) is a separate client-side provider and is not part of this API.
namespace dp_master_server_protocol
{
    constexpr std::uint16_t DEFAULT_MASTER_SERVER_PORT = 20810;
    constexpr std::size_t MAX_PACKET_SIZE = 1400;

    enum class PacketType
    {
        unknown,
        getinfo,
    };

    struct Packet
    {
        PacketType type = PacketType::unknown;
        std::string challenge;
    };

    struct ServerInfo
    {
        std::uint16_t protocol = 0;
        std::string product;
        std::string description;
        std::vector<std::pair<std::string, std::string>> key_values;
    };

    inline bool is_whitespace(const char value)
    {
        return value == ' ' || value == '\t' || value == '\r' || value == '\n';
    }

    inline std::string sanitize_field(const std::string& value)
    {
        std::string result;
        result.reserve(value.size());

        for (const unsigned char ch : value)
        {
            if (ch == '\\')
            {
                // Backslashes delimit info-string fields.
                result.push_back('/');
            }
            else if (ch < 0x20 || ch == 0x7f)
            {
                result.push_back(' ');
            }
            else
            {
                result.push_back(static_cast<char>(ch));
            }
        }

        return result;
    }

    inline void append_field(std::string& output, const std::string& key, const std::string& value)
    {
        output.push_back('\\');
        output += sanitize_field(key);
        output.push_back('\\');
        output += sanitize_field(value);
    }

    inline std::string heartbeat_packet()
    {
        return std::string("\xff\xff\xff\xff", 4) + "heartbeat";
    }

    inline std::string info_response_packet(
        const ServerInfo& info,
        const std::string& challenge)
    {
        std::string output("\xff\xff\xff\xff", 4);
        output += "infoResponse ";

        std::string fields;
        append_field(fields, "gamename", info.product);
        append_field(fields, "protocol", std::to_string(info.protocol));

        for (const auto& [key, value] : info.key_values)
        {
            // These fields are owned by this helper and must not be shadowed by
            // duplicate values supplied through SetKeyValue().
            if (key == "gamename" || key == "protocol" ||
                key == "hostname" || key == "challenge")
            {
                continue;
            }

            append_field(fields, key, value);
        }

        append_field(fields, "hostname", info.description);
        append_field(fields, "challenge", challenge);
        output += fields;
        return output;
    }

    inline bool parse_server_packet(const void* raw, const int byte_count, Packet& output)
    {
        output = Packet{};

        if (!raw || byte_count < 5 || static_cast<std::size_t>(byte_count) > MAX_PACKET_SIZE)
        {
            return false;
        }

        const auto* bytes = static_cast<const unsigned char*>(raw);
        static constexpr unsigned char prefix[] = {0xff, 0xff, 0xff, 0xff};
        if (std::memcmp(bytes, prefix, sizeof(prefix)) != 0)
        {
            return false;
        }

        const char* payload = reinterpret_cast<const char*>(bytes + sizeof(prefix));
        const std::size_t payload_size = static_cast<std::size_t>(byte_count) - sizeof(prefix);

        std::size_t command_end = 0;
        while (command_end < payload_size &&
               !is_whitespace(payload[command_end]) &&
               payload[command_end] != '\0')
        {
            ++command_end;
        }

        if (command_end != 7 || std::string(payload, command_end) != "getinfo")
        {
            return false;
        }

        std::size_t challenge_start = command_end;
        while (challenge_start < payload_size && is_whitespace(payload[challenge_start]))
        {
            ++challenge_start;
        }

        if (challenge_start >= payload_size || payload[challenge_start] == '\0')
        {
            return false;
        }

        std::size_t challenge_end = challenge_start;
        while (challenge_end < payload_size &&
               !is_whitespace(payload[challenge_end]) &&
               payload[challenge_end] != '\0')
        {
            ++challenge_end;
        }

        if (challenge_end == challenge_start)
        {
            return false;
        }

        const std::string challenge(payload + challenge_start, challenge_end - challenge_start);
        for (const unsigned char ch : challenge)
        {
            if (ch < 0x21 || ch == 0x7f || ch == '\\')
            {
                return false;
            }
        }

        // Some engines pad the datagram after a NUL. Ignore those bytes, but
        // reject extra text when the packet is not NUL-terminated.
        if (challenge_end < payload_size && payload[challenge_end] != '\0')
        {
            for (std::size_t i = challenge_end; i < payload_size; ++i)
            {
                if (payload[i] == '\0')
                {
                    break;
                }
                if (!is_whitespace(payload[i]))
                {
                    return false;
                }
            }
        }

        output.type = PacketType::getinfo;
        output.challenge = challenge;
        return true;
    }
}
