#include "auth_ticket_validation.h"

#include <array>
#include <cstdint>
#include <cstring>

int main()
{
    SteamAuthTicketFields fields{};

    if (parse_steam_auth_ticket(nullptr, 20, &fields)) return 1;
    if (parse_steam_auth_ticket("x", 19, &fields)) return 2;
    if (parse_steam_auth_ticket("x", 20, nullptr)) return 3;

    std::array<std::uint8_t, 20> ticket{};
    ticket[0] = 0x14;
    ticket[4] = ticket[5] = ticket[6] = ticket[7] = 123;

    const std::uint32_t number = 42;
    const std::uint64_t steam_id = 76561198000000000ULL;
    std::memcpy(ticket.data() + 8, &number, sizeof(number));
    std::memcpy(ticket.data() + 12, &steam_id, sizeof(steam_id));

    if (!parse_steam_auth_ticket(ticket.data(), ticket.size(), &fields)) return 4;
    if (fields.ticket_number != number) return 5;
    if (fields.steam_id != steam_id) return 6;

    auto malformed = ticket;
    malformed[0] = 0x13;
    if (parse_steam_auth_ticket(malformed.data(), malformed.size(), &fields)) return 7;

    malformed = ticket;
    const std::uint32_t zero = 0;
    std::memcpy(malformed.data() + 8, &zero, sizeof(zero));
    if (parse_steam_auth_ticket(malformed.data(), malformed.size(), &fields)) return 8;

    malformed = ticket;
    const std::uint64_t no_id = 0;
    std::memcpy(malformed.data() + 12, &no_id, sizeof(no_id));
    if (parse_steam_auth_ticket(malformed.data(), malformed.size(), &fields)) return 9;

    if (!steam_auth_ticket_identity_matches(steam_id, 0)) return 10;
    if (!steam_auth_ticket_identity_matches(steam_id, steam_id)) return 11;
    if (steam_auth_ticket_identity_matches(steam_id, steam_id + 1)) return 12;

    // The 20-byte legacy ticket above carries no server bytes.
    if (fields.has_server_ticket) return 13;

    // SAPIE-mode envelope: write then parse must round-trip the server bytes.
    std::array<std::uint8_t, steam_auth_ticket_server_size> server_ticket{};
    for (std::size_t i = 0; i < server_ticket.size(); ++i) server_ticket[i] = static_cast<std::uint8_t>(i * 7 + 1);

    std::array<std::uint8_t, 234> sapie_ticket{};
    std::size_t written = write_steam_auth_ticket(sapie_ticket.data(), sapie_ticket.size(), steam_id, number,
                                                  server_ticket.data(), server_ticket.size());
    if (written != steam_auth_ticket_sapie_size) return 14;
    SteamAuthTicketFields sapie_fields{};
    if (!parse_steam_auth_ticket(sapie_ticket.data(), written, &sapie_fields)) return 15;
    if (!sapie_fields.has_server_ticket) return 16;
    if (sapie_fields.server_ticket != server_ticket) return 17;
    if (sapie_fields.steam_id != steam_id || sapie_fields.ticket_number != number) return 18;

    // A larger buffer with trailing legacy filler still parses (games that
    // forwarded the whole 234-byte buffer instead of *pcbTicket).
    if (!parse_steam_auth_ticket(sapie_ticket.data(), sapie_ticket.size(), &sapie_fields)) return 19;
    if (sapie_fields.server_ticket != server_ticket) return 20;

    // Truncated server bytes parse as a legacy ticket with no server bytes,
    // which SAPIE-mode validation rejects.
    if (!parse_steam_auth_ticket(sapie_ticket.data(), steam_auth_ticket_sapie_size - 1, &sapie_fields)) return 21;
    if (sapie_fields.has_server_ticket) return 22;
    if (write_steam_auth_ticket(sapie_ticket.data(), steam_auth_ticket_sapie_size - 1, steam_id, number,
                                server_ticket.data(), server_ticket.size()) != 0) return 23;
    if (write_steam_auth_ticket(nullptr, 234, steam_id, number, server_ticket.data(), server_ticket.size()) != 0) return 24;
    if (write_steam_auth_ticket(sapie_ticket.data(), 234, 0, number, server_ticket.data(), server_ticket.size()) != 0) return 25;
    if (write_steam_auth_ticket(sapie_ticket.data(), 234, steam_id, 0, server_ticket.data(), server_ticket.size()) != 0) return 26;
    if (write_steam_auth_ticket(sapie_ticket.data(), 234, steam_id, number, server_ticket.data(), 16) != 0) return 27;

    // Altering any server byte changes the parsed ticket (server-side hash
    // comparison is what ultimately rejects it; parsing must not hide it).
    auto altered = sapie_ticket;
    altered[steam_auth_ticket_server_offset + 5] ^= 0xff;
    if (!parse_steam_auth_ticket(altered.data(), written, &sapie_fields)) return 28;
    if (sapie_fields.server_ticket == server_ticket) return 29;

    return 0;
}
