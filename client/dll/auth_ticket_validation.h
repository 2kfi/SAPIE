#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Envelope layout shared with the ticket manager:
//   bytes 0..3   header 0x14 0x00 0x00 0x00
//   bytes 4..7   unused padding (legacy filler)
//   bytes 8..11  ticket number (server-assigned in SAPIE mode)
//   bytes 12..19 SteamID the ticket was issued to
//   bytes 20..51 server-issued ticket bytes (SAPIE mode only, 32 bytes)
//
// This validates structure only, not cryptographic authenticity: in SAPIE
// mode authenticity is established by asking the server to validate the
// embedded bytes, never by parsing the envelope locally.
inline constexpr std::size_t steam_auth_ticket_server_offset = 20;
inline constexpr std::size_t steam_auth_ticket_server_size = 32;
inline constexpr std::size_t steam_auth_ticket_sapie_size =
    steam_auth_ticket_server_offset + steam_auth_ticket_server_size;

struct SteamAuthTicketFields
{
    std::uint64_t steam_id = 0;
    std::uint32_t ticket_number = 0;
    std::array<std::uint8_t, steam_auth_ticket_server_size> server_ticket{};
    bool has_server_ticket = false;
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

    if (ticket_size >= steam_auth_ticket_sapie_size) {
        std::memcpy(parsed.server_ticket.data(), bytes + steam_auth_ticket_server_offset,
                    steam_auth_ticket_server_size);
        parsed.has_server_ticket = true;
    }

    *fields = parsed;
    return true;
}

// Writes a SAPIE-mode envelope carrying the server-issued ticket bytes.
// Returns the ticket size, or 0 when the buffer cannot hold it.
inline std::size_t write_steam_auth_ticket(
    void *ticket,
    std::size_t ticket_size,
    std::uint64_t steam_id,
    std::uint32_t ticket_number,
    const std::uint8_t *server_ticket,
    std::size_t server_ticket_size)
{
    constexpr std::size_t steam_id_offset = 12;
    constexpr std::size_t ticket_number_offset = 8;

    if (!ticket || !server_ticket || steam_id == 0 || ticket_number == 0 ||
        server_ticket_size != steam_auth_ticket_server_size ||
        ticket_size < steam_auth_ticket_sapie_size) {
        return 0;
    }

    auto *bytes = static_cast<std::uint8_t *>(ticket);
    std::memset(bytes, 0, steam_auth_ticket_sapie_size);
    bytes[0] = 0x14;
    std::memcpy(bytes + ticket_number_offset, &ticket_number, sizeof(ticket_number));
    std::memcpy(bytes + steam_id_offset, &steam_id, sizeof(steam_id));
    std::memcpy(bytes + steam_auth_ticket_server_offset, server_ticket, steam_auth_ticket_server_size);
    return steam_auth_ticket_sapie_size;
}
