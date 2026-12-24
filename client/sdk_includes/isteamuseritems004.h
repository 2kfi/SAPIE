
#ifndef ISTEAMUSERITEMS004_H
#define ISTEAMUSERITEMS004_H
#ifdef STEAM_WIN32
#pragma once
#endif

#include "steam_api_common.h"

#ifndef STEAM_ITEMS_TYPES_DEFINED
#define STEAM_ITEMS_TYPES_DEFINED
typedef int32 EItemQuality;
typedef int32 EItemCriteriaOperator;
typedef uint32 HNewItemRequest;
const HNewItemRequest k_HNewItemRequestInvalid = 0;
#endif

class ISteamUserItems004
{
public:
	virtual SteamAPICall_t LoadItems() = 0;
	virtual SteamAPICall_t GetItemCount() = 0;
	virtual bool GetItemIterative( uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount ) = 0;
	virtual bool GetItemByID( uint64 ulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount ) = 0;
	virtual bool GetItemAttribute( uint64 ulItemID, uint32 unAttributeIndex, uint32 *punAttributeDefIndex, float *pflAttributeValue ) = 0;
	virtual SteamAPICall_t UpdateInventoryPos( uint64 ulItemID, uint32 unNewInventoryPos ) = 0;
	virtual SteamAPICall_t DeleteItem( uint64 ulItemID ) = 0;
	virtual SteamAPICall_t GetItemBlob( uint64 ulItemID ) = 0;
	virtual SteamAPICall_t SetItemBlob( uint64 ulItemID, const void *pubBlob, uint32 cubBlob ) = 0;
	virtual SteamAPICall_t DropItem( uint64 ulItemID ) = 0;
};

// SKYNET spec ..._VERSION004 is sourced from isteamuseritems.h
// (class ISteamUserItems): the latest unsuffixed class is this layout.
typedef ISteamUserItems004 ISteamUserItems;

#endif // ISTEAMUSERITEMS004_H
