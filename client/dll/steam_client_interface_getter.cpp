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

   You should have received a copy of the GNU Lesser General Public License
   along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#include "steam_client_interface_getter.h"
#include "dll.h"

void *steam_client_get_generic_interface_with_fallback(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion)
{
    if (!pchVersion) return NULL;

    // The function name is retained to avoid changing the existing flat API
    // call sites. Deliberately do not guess a substitute interface version:
    // an unknown version may have a different vtable layout.
    return get_steam_client()->GetISteamGenericInterface(hSteamUser, hSteamPipe, pchVersion);
}
