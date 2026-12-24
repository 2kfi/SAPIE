/* Copyright (C) 2019 Mr Goldberg
   This file is part of the Goldberg Emulator

   The Goldberg Emulator is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 3 of the License, or (at your option) any later version.

   The Goldberg Emulator is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#include "steam_client_interface_getter.h"
#include "dll.h"
#include "interface_version.h"

static bool version_has_prefix(const char *pchVersion, const char *pchPrefix)
{
    return pchVersion && strstr(pchVersion, pchPrefix) == pchVersion;
}

// Latest version string accepted by Steam_Client for each known interface
// family. Only consulted after GetISteamGenericInterface returned NULL for
// the requested version, so families whose getters already fall back to
// latest (e.g. SteamNetworking, SteamUtils) are not listed here.
static const char *latest_generic_interface_version(const char *pchVersion)
{
    if (version_has_prefix(pchVersion, "SteamNetworkingSocketsSerialized")) {
        return "SteamNetworkingSocketsSerialized005";
    } else if (version_has_prefix(pchVersion, "SteamNetworkingSockets")) {
        return STEAMNETWORKINGSOCKETS_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "SteamNetworkingMessages")) {
        return STEAMNETWORKINGMESSAGES_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "SteamNetworkingUtils")) {
        return STEAMNETWORKINGUTILS_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMUNIFIEDMESSAGES_INTERFACE_VERSION")) {
        return STEAMUNIFIEDMESSAGES_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMUGC_INTERFACE_VERSION")) {
        return STEAMUGC_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMAPPLIST_INTERFACE_VERSION")) {
        return STEAMAPPLIST_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMMUSICREMOTE_INTERFACE_VERSION")) {
        return STEAMMUSICREMOTE_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMMUSIC_INTERFACE_VERSION")) {
        return STEAMMUSIC_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMHTMLSURFACE_INTERFACE_VERSION")) {
        return STEAMHTMLSURFACE_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMINVENTORY_INTERFACE")) {
        return STEAMINVENTORY_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMVIDEO_INTERFACE")) {
        return STEAMVIDEO_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMPARENTALSETTINGS_INTERFACE_VERSION")) {
        return STEAMPARENTALSETTINGS_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMREMOTEPLAY_INTERFACE_VERSION")) {
        return STEAMREMOTEPLAY_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMHTTP_INTERFACE_VERSION")) {
        return STEAMHTTP_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "STEAMSCREENSHOTS_INTERFACE_VERSION")) {
        return STEAMSCREENSHOTS_INTERFACE_VERSION;
    } else if (version_has_prefix(pchVersion, "SteamMatchGameSearch")) {
        return "SteamMatchGameSearch001";
    } else if (version_has_prefix(pchVersion, "SteamParties")) {
        return "SteamParties002";
    } else if (version_has_prefix(pchVersion, "SteamInput")) {
        return STEAMINPUT_INTERFACE_VERSION;
    }

    return NULL;
}

void *steam_client_get_generic_interface_with_fallback(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion)
{
    if (!pchVersion) return NULL;

    void *result = get_steam_client()->GetISteamGenericInterface(hSteamUser, hSteamPipe, pchVersion);
    if (result) return result;

    // STEAMTIMELINE_INTERFACE_V001-V004 are now handled by
    // Steam_Client::GetISteamGenericInterface / GetISteamTimeline (returns
    // the Steam_Timeline stub as void*), so the exact-version call above
    // normally succeeds. No special-case fallback is needed here.

    const char *latest = latest_generic_interface_version(pchVersion);
    if (!latest || steam_interface_version_matches(pchVersion, latest)) return NULL;

    PRINT_DEBUG("steam_client_get_generic_interface_with_fallback: falling back from %s to latest %s\n", pchVersion, latest);
    return get_steam_client()->GetISteamGenericInterface(hSteamUser, hSteamPipe, latest);
}
