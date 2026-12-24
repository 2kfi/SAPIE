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

#ifndef __INCLUDED_STEAM_GAMESERVERITEMS_H__
#define __INCLUDED_STEAM_GAMESERVERITEMS_H__

#include "base.h"
#include "../sdk_includes/isteamgameserveritems001.h"
#include "../sdk_includes/isteamgameserveritems002.h"
#include "../sdk_includes/isteamgameserveritems003.h"
#include "../sdk_includes/isteamgameserveritems004.h"

// Minimal Steam_GameServerItems stub (SKYNET: STEAMGAMESERVERITEMS 001-004).
// Not wired into Steam_Client / dll.cpp yet. ISteamGameServerItems (latest,
// unsuffixed in the spec source for ...VERSION004) is typedef'd to
// ISteamGameServerItems004 in isteamgameserveritems004.h, so inheriting
// ...004 also provides the latest interface. Signatures shared between
// versions are implemented once and override every matching base slot.
class Steam_GameServerItems :
public ISteamGameServerItems001,
public ISteamGameServerItems002,
public ISteamGameServerItems003,
public ISteamGameServerItems004
{
    class Settings *settings;
    class Networking *network;
    class SteamCallResults *callback_results;
    class SteamCallBacks *callbacks;
public:
    Steam_GameServerItems() :
        settings(nullptr),
        network(nullptr),
        callback_results(nullptr),
        callbacks(nullptr)
    {
    }

    Steam_GameServerItems(class Settings *settings, class Networking *network, class SteamCallResults *callback_results, class SteamCallBacks *callbacks) :
        settings(settings),
        network(network),
        callback_results(callback_results),
        callbacks(callbacks)
    {
    }

    ~Steam_GameServerItems()
    {
    }

    // 001-003 (void in 003, SteamAPICall_t as LoadItems in 004)
    void LoadItems_old( CSteamID ownerID )
    {
        PRINT_DEBUG("Steam_GameServerItems::LoadItems_old\n");
    }

    SteamAPICall_t LoadItems( CSteamID ownerID )
    {
        PRINT_DEBUG("Steam_GameServerItems::LoadItems\n");
        return 0;
    }

    void GetItemCount_old( CSteamID ownerID )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemCount_old\n");
    }

    SteamAPICall_t GetItemCount( CSteamID ownerID )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemCount\n");
        return 0;
    }

    // 001/002 shape (no quantity)
    bool GetItemIterative( CSteamID ownerID, uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemIterative\n");
        if (pulItemID) *pulItemID = 0;
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    // 003/004 shape (adds quantity)
    bool GetItemIterative( CSteamID ownerID, uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemIterative quantity\n");
        if (pulItemID) *pulItemID = 0;
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punQuantity) *punQuantity = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    // 001/002 shape (no owner, no quantity)
    bool GetItemByID( uint64 ulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemByID\n");
        if (punItemDefIndex) *punItemDefIndex = 0;
        if (punItemLevel) *punItemLevel = 0;
        if (peQuality) *peQuality = static_cast<EItemQuality>(0);
        if (punInventoryPos) *punInventoryPos = 0;
        if (punAttributeCount) *punAttributeCount = 0;
        return false;
    }

    // 003/004 shape (adds owner and quantity)
    bool GetItemByID( uint64 ulItemID, CSteamID *pOwnerID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemByID owner\n");
        if (pOwnerID) *pOwnerID = CSteamID();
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
        PRINT_DEBUG("Steam_GameServerItems::GetItemAttribute\n");
        if (punAttributeDefIndex) *punAttributeDefIndex = 0;
        if (pflAttributeValue) *pflAttributeValue = 0.0f;
        return false;
    }

    // 001/002 shape (level + quality up front)
    HNewItemRequest CreateNewItemRequest( CSteamID steamID, uint32 unItemLevel, EItemQuality eQuality )
    {
        PRINT_DEBUG("Steam_GameServerItems::CreateNewItemRequest old\n");
        return 0;
    }

    // 003/004 shape (level/quality/pos/quantity added separately below)
    HNewItemRequest CreateNewItemRequest( CSteamID steamID )
    {
        PRINT_DEBUG("Steam_GameServerItems::CreateNewItemRequest\n");
        return 0;
    }

    bool AddNewItemLevel( HNewItemRequest handle, uint32 unItemLevel )
    {
        PRINT_DEBUG("Steam_GameServerItems::AddNewItemLevel\n");
        return false;
    }

    bool AddNewItemQuality( HNewItemRequest handle, EItemQuality eQuality )
    {
        PRINT_DEBUG("Steam_GameServerItems::AddNewItemQuality\n");
        return false;
    }

    bool SetNewItemInitialInventoryPos( HNewItemRequest handle, uint32 unInventoryPos )
    {
        PRINT_DEBUG("Steam_GameServerItems::SetNewItemInitialInventoryPos\n");
        return false;
    }

    bool SetNewItemInitialQuantity( HNewItemRequest handle, uint32 unQuantity )
    {
        PRINT_DEBUG("Steam_GameServerItems::SetNewItemInitialQuantity\n");
        return false;
    }

    bool AddNewItemCriteria( HNewItemRequest handle, const char *pchField, EItemCriteriaOperator eOperator, float flValue, bool bRequired )
    {
        PRINT_DEBUG("Steam_GameServerItems::AddNewItemCriteria float\n");
        return false;
    }

    bool AddNewItemCriteria( HNewItemRequest handle, const char *pchField, EItemCriteriaOperator eOperator, const char *pchValue, bool bRequired )
    {
        PRINT_DEBUG("Steam_GameServerItems::AddNewItemCriteria string\n");
        return false;
    }

    void SendNewItemRequest_old( HNewItemRequest handle )
    {
        PRINT_DEBUG("Steam_GameServerItems::SendNewItemRequest_old\n");
    }

    SteamAPICall_t SendNewItemRequest( HNewItemRequest handle )
    {
        PRINT_DEBUG("Steam_GameServerItems::SendNewItemRequest\n");
        return 0;
    }

    void GrantItemToUser_old( uint64 ulItemID, CSteamID steamIDRecipient )
    {
        PRINT_DEBUG("Steam_GameServerItems::GrantItemToUser_old\n");
    }

    SteamAPICall_t GrantItemToUser( uint64 ulItemID, CSteamID steamIDRecipient )
    {
        PRINT_DEBUG("Steam_GameServerItems::GrantItemToUser\n");
        return 0;
    }

    void DeleteTemporaryItem_old( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_GameServerItems::DeleteTemporaryItem_old\n");
    }

    SteamAPICall_t DeleteTemporaryItem( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_GameServerItems::DeleteTemporaryItem\n");
        return 0;
    }

    void DeleteAllTemporaryItems_old()
    {
        PRINT_DEBUG("Steam_GameServerItems::DeleteAllTemporaryItems_old\n");
    }

    SteamAPICall_t DeleteAllTemporaryItems()
    {
        PRINT_DEBUG("Steam_GameServerItems::DeleteAllTemporaryItems\n");
        return 0;
    }

    SteamAPICall_t UpdateQuantity( uint64 ulItemID, uint32 unNewQuantity )
    {
        PRINT_DEBUG("Steam_GameServerItems::UpdateQuantity\n");
        return 0;
    }

    SteamAPICall_t GetItemBlob( uint64 ulItemID )
    {
        PRINT_DEBUG("Steam_GameServerItems::GetItemBlob\n");
        return 0;
    }

    SteamAPICall_t SetItemBlob( uint64 ulItemID, const void *pubBlob, uint32 cubBlob )
    {
        PRINT_DEBUG("Steam_GameServerItems::SetItemBlob\n");
        return 0;
    }
};

#endif // __INCLUDED_STEAM_GAMESERVERITEMS_H__
