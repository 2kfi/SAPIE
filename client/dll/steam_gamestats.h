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

#ifndef STEAM_GAMESTATS_H
#define STEAM_GAMESTATS_H

#include "base.h"
#include "../sdk_includes/isteamgamestats.h"

// Stub for SteamGameStats001. Slots 0-12 (13 methods) per
// tools/skynet/specs/SteamGameStats001.txt; nothing is recorded or sent to
// the server yet. Safe defaults: SteamAPICall_t 0 (k_uAPICallInvalid) for the
// two session calls, k_EResultFail for every EResult call, out-param zeroed.
// Dispatch wiring is done by the parent session.
class Steam_GameStats : public ISteamGameStats
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
public:
    Steam_GameStats()
    {
        this->settings = nullptr;
        this->network = nullptr;
        this->callback_results = nullptr;
        this->callbacks = nullptr;
    }

    Steam_GameStats(class Settings *settings, class Networking *network, class SteamCallResults *callback_results, class SteamCallBacks *callbacks)
    {
        this->settings = settings;
        this->network = network;
        this->callback_results = callback_results;
        this->callbacks = callbacks;
    }

    SteamAPICall_t GetNewSession( int8 nAccountType, uint64 ulAccountID, int32 nAppID, RTime32 rtTimeStarted )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return 0;
    }

    SteamAPICall_t EndSession( uint64 ulSessionID, RTime32 rtTimeEnded, int nReasonCode )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return 0;
    }

    EResult AddSessionAttributeInt( uint64 ulSessionID, const char *pstrName, int32 nData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddSessionAttributeString( uint64 ulSessionID, const char *pstrName, const char *pstrData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddSessionAttributeFloat( uint64 ulSessionID, const char *pstrName, float fData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddNewRow( uint64 *pulRowID, uint64 ulSessionID, const char *pstrTableName )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        if (pulRowID)
            *pulRowID = 0;
        return k_EResultFail;
    }

    EResult CommitRow( uint64 ulRowID )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult CommitOutstandingRows( uint64 ulSessionID )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddRowAttributeInt( uint64 ulRowID, const char *pstrName, int32 nData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    // Spec spelling (sic): AddRowAtributeString
    EResult AddRowAtributeString( uint64 ulRowID, const char *pstrName, const char *pstrData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddRowAttributeFloat( uint64 ulRowID, const char *pstrName, float fData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddSessionAttributeInt64( uint64 ulSessionID, const char *pstrName, int64 llData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }

    EResult AddRowAttributeInt64( uint64 ulRowID, const char *pstrName, int64 llData )
    {
        PRINT_DEBUG("%s\n", __FUNCTION__);
        return k_EResultFail;
    }
};

#endif // STEAM_GAMESTATS_H
