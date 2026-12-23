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

    if (!steam_auth_ticket_identity_matches(steam_id, 0)) return 10;\n    if (!steam_auth_ticket_identity_matches(steam_id, steam_id)) return 11;\n    if (steam_auth_ticket_identity_matches(steam_id, steam_id + 1)) return 12;\n\n    return 0;
}
