#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// This validates the emulator's ticket envelope, not cryptographic authenticity.
struct SteamAuthTicketFields
{
    std::uint64_t steam_id = 0;
    std::uint32_t ticket_number = 0;
};

inline bool steam_auth_ticket_identity_matches(std::uint64_t ticket_steam_id, std::uint64_t expected_steam_id)
{
    return expected_steam_id == 0 || ticket_steam_id == expected_steam_id;
}

inline bool parse_steam_auth_ticket(
    const void *ticket,
    std::size_t ticket_size,
    SteamAuthTicketFields *fields)
{
    constexpr std::uint8_t expected_header[4] = {0x14, 0x00, 0x00, 0x00};
    constexpr std::size_t steam_id_offset = 12;
    constexpr std::size_t ticket_number_offset = 8;
    constexpr std::size_t minimum_ticket_size = steam_id_offset + sizeof(std::uint64_t);

    if (!ticket || !fields || ticket_size < minimum_ticket_size) {
        return false;
    }

    const auto *bytes = static_cast<const std::uint8_t *>(ticket);
    if (std::memcmp(bytes, expected_header, sizeof(expected_header)) != 0) {
        return false;
    }

    SteamAuthTicketFields parsed;
    std::memcpy(&parsed.ticket_number, bytes + ticket_number_offset, sizeof(parsed.ticket_number));
    std::memcpy(&parsed.steam_id, bytes + steam_id_offset, sizeof(parsed.steam_id));

    if (parsed.ticket_number == 0 || parsed.steam_id == 0) {
        return false;
    }

    *fields = parsed;
    return true;
}
