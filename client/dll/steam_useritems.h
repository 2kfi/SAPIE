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

#ifndef __INCLUDED_STEAM_USERITEMS_H__
#define __INCLUDED_STEAM_USERITEMS_H__

#include "base.h"
#include "../sdk_includes/isteamuseritems001.h"
#include "../sdk_includes/isteamuseritems002.h"
#include "../sdk_includes/isteamuseritems003.h"
#include "../sdk_includes/isteamuseritems004.h"

// Minimal Steam_UserItems stub (SKYNET: STEAMUSERITEMS 001-004).
// Not wired into Steam_Client / dll.cpp yet. ISteamUserItems (latest,
// unsuffixed in the spec source for ...VERSION004) is typedef'd to
// ISteamUserItems004 in isteamuseritems004.h, so inheriting ...004 also
// provides the latest interface. Signatures shared between versions are
// implemented once and override every matching base slot.
class Steam_UserItems :
public ISteamUserItems001,
public ISteamUserItems002,
public ISteamUserItems003,
public ISteamUserItems004
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
public:
    Steam_UserItems() :
        settings(nullptr),
        network(nullptr),
        callback_results(nullptr),
        callbacks(nullptr)
    {
    }

    Steam_UserItems(class Settings *settings, class Networking *network, class SteamCallResults *callback_results, class SteamCallBacks *callbacks) :
        settings(settings),
        network(network),
        callback_results(callback_results),
        callbacks(callbacks)
    {
    }

    ~Steam_UserItems()
    {
    }

    // 001/002 (void), 003/004 (SteamAPICall_t, unsuffixed name)
    void LoadItems_old()
    {
        PRINT_DEBUG("Steam_UserItems::LoadItems_old\n");
    }

    SteamAPICall_t LoadItems()
    {
        PRINT_DEBUG("Steam_UserItems::LoadItems\n");
        return 0;
    }

    void GetItemCount_old()
    {
        PRINT_DEBUG("Steam_UserItems::GetItemCount_old\n");
    }

    SteamAPICall_t GetItemCount()
    {
        PRINT_DEBUG("Steam_UserItems::GetItemCount\n");
        return 0;
    }

    // 001 shape (no quantity)
    bool GetItemIterative( uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_UserItems::GetItemIterative\n");
        if (pulItemID) *pulItemID = 0;
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    // 002-004 shape (adds quantity)
    bool GetItemIterative( uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_UserItems::GetItemIterative quantity\n");
        if (pulItemID) *pulItemID = 0;
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punQuantity) *punQuantity = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    // 001 shape (no quantity)
    bool GetItemByID( uint64 ulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_UserItems::GetItemByID\n");
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    // 002-004 shape (adds quantity)
    bool GetItemByID( uint64 ulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_UserItems::GetItemByID quantity\n");
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punQuantity) *punQuantity = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    bool GetItemAttribute( uint64 ulItemID, uint32 unAttributeIndex, uint32 *punAttributeDefIndex, float *pflAttributeValue )
    {
        PRINT_DEBUG("Steam_UserItems::GetItemAttribute\n");
        if (punAttributeDefIndex) *punAttributeDefIndex = 0;
        if (pflAttributeValue) *pflAttributeValue = 0.0f;
        return false;
    }

    void UpdateInventoryPos_old( uint64 ulItemID, uint32 unNewInventoryPos )
    {
        PRINT_DEBUG("Steam_UserItems::UpdateInventoryPos_old\n");
    }

    SteamAPICall_t UpdateInventoryPos( uint64 ulItemID, uint32 unNewInventoryPos )
    {
        PRINT_DEBUG("Steam_UserItems::UpdateInventoryPos\n");
        return 0;
    }

    void DropItem_old( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_UserItems::DropItem_old\n");
    }

    // 003 slot 6 (spec name DropItem_old2)
    SteamAPICall_t DropItem_old2( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_UserItems::DropItem_old2\n");
        return 0;
    }

    // 004 slot 6
    SteamAPICall_t DeleteItem( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_UserItems::DeleteItem\n");
        return 0;
    }

    SteamAPICall_t GetItemBlob( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_UserItems::GetItemBlob\n");
        return 0;
    }

    SteamAPICall_t SetItemBlob( uint64 ulItemID, const void *pubBlob, uint32 cubBlob )
    {
        PRINT_DEBUG("Steam_UserItems::SetItemBlob\n");
        return 0;
    }

    // 004 slot 9
    SteamAPICall_t DropItem( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_UserItems::DropItem\n");
        return 0;
    }
};

#endif // __INCLUDED_STEAM_USERITEMS_H__
