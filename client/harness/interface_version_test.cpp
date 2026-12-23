#include "interface_version.h"

int main()
{
    constexpr const char *supported = "SteamUser023";

    if (!steam_interface_version_matches(supported, supported)) return 1;
    if (steam_interface_version_matches(nullptr, supported)) return 2;
    if (steam_interface_version_matches("", supported)) return 3;
    if (steam_interface_version_matches("SteamUser022", supported)) return 4;
    if (steam_interface_version_matches("steamuser023", supported)) return 5;
    if (steam_interface_version_matches("SteamUser023-extra", supported)) return 6;
    if (steam_interface_version_matches(supported, nullptr)) return 7;

    return 0;
}
