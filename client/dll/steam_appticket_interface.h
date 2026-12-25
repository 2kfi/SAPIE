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

#ifndef STEAM_APPTICKET_INTERFACE_H
#define STEAM_APPTICKET_INTERFACE_H

#include "base.h"
#include "../sdk_includes/isteamappticket.h"

// Stub for STEAMAPPTICKET_INTERFACE_VERSION001 (1 slot). This is the legacy
// ISteamAppTicket interface, NOT the AppTicket ticket manager in appticket.h.
// Safe default: no ticket bytes, all out-params zeroed, return 0.
// Dispatch wiring is done by the parent session.
class Steam_AppTicket : public ISteamAppTicket
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
public:
    Steam_AppTicket()
    {
        this->settings = nullptr;
        this->network = nullptr;
        this->callback_results = nullptr;
        this->callbacks = nullptr;
    }

    Steam_AppTicket(class Settings *settings, class Networking *network, class SteamCallResults *callback_results, class SteamCallBacks *callbacks)
    {
        this->settings = settings;
        this->network = network;
        this->callback_results = callback_results;
        this->callbacks = callbacks;
    }

    uint32 GetAppOwnershipTicketData( uint32 nAppID, void *pvBuffer, uint32 cbBufferLength, uint32 *piAppId, uint32 *piSteamId, uint32 *piSignature, uint32 *pcbSignature )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);

        if (pvBuffer && cbBufferLength)
            memset(pvBuffer, 0, cbBufferLength);
        if (piAppId)
            *piAppId = 0;
        if (piSteamId)
            *piSteamId = 0;
        if (piSignature)
            *piSignature = 0;
        if (pcbSignature)
            *pcbSignature = 0;
        return 0;
    }
};

#endif // STEAM_APPTICKET_INTERFACE_H
