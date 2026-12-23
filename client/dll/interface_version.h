#pragma once

#include <cstring>

// Interface factory comparisons must be exact. A null request is never a match.
inline bool steam_interface_version_matches(const char *requested, const char *supported)
{
    return requested && supported && std::strcmp(requested, supported) == 0;
}
