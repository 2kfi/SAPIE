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

#ifndef STEAM_APPDISABLEUPDATE_H
#define STEAM_APPDISABLEUPDATE_H

#include "base.h"
#include "../sdk_includes/isteamappdisableupdate.h"

// Stub for SteamAppDisableUpdate001 (1 slot). Safe no-op: SAPIE has no
// client-side app update to disable, so the remaining-seconds request is
// simply dropped. Dispatch wiring is done by the parent session.
class Steam_AppDisableUpdate : public ISteamAppDisableUpdate
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
public:
    Steam_AppDisableUpdate()
    {
        this->settings = nullptr;
        this->network = nullptr;
        this->callback_results = nullptr;
        this->callbacks = nullptr;
    }

    Steam_AppDisableUpdate(class Settings *settings, class Networking *network, class SteamCallResults *callback_results, class SteamCallBacks *callbacks)
    {
        this->settings = settings;
        this->network = network;
        this->callback_results = callback_results;
        this->callbacks = callbacks;
    }

    void SetAppUpdateDisabledSecondsRemaining( int32 nSeconds )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
    }
};

#endif // STEAM_APPDISABLEUPDATE_H
