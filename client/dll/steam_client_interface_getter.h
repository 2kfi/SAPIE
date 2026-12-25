#pragma once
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

#ifndef __INCLUDED_STEAM_CLIENT_INTERFACE_GETTER_H__
#define __INCLUDED_STEAM_CLIENT_INTERFACE_GETTER_H__

#include "base.h"

// Routes the requested version through Steam_Client without substituting
// another version. Unknown or ABI-unverified versions return NULL. The legacy
// function name is retained to avoid churn in the flat API call sites.
void *steam_client_get_generic_interface_with_fallback(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion);

#endif // __INCLUDED_STEAM_CLIENT_INTERFACE_GETTER_H__
