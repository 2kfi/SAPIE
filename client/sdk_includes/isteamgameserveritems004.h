
#ifndef ISTEAMGAMESERVERITEMS004_H
#define ISTEAMGAMESERVERITEMS004_H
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

class ISteamGameServerItems004
{
public:
	virtual SteamAPICall_t LoadItems( CSteamID ownerID ) = 0;
	virtual SteamAPICall_t GetItemCount( CSteamID ownerID ) = 0;
	virtual bool GetItemIterative( CSteamID ownerID, uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount ) = 0;
	virtual bool GetItemByID( uint64 ulItemID, CSteamID *pOwnerID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punQuantity, uint32 *punAttributeCount ) = 0;
	virtual bool GetItemAttribute( uint64 ulItemID, uint32 unAttributeIndex, uint32 *punAttributeDefIndex, float *pflAttributeValue ) = 0;
	virtual HNewItemRequest CreateNewItemRequest( CSteamID steamID ) = 0;
	virtual bool AddNewItemLevel( HNewItemRequest handle, uint32 unItemLevel ) = 0;
	virtual bool AddNewItemQuality( HNewItemRequest handle, EItemQuality eQuality ) = 0;
	virtual bool SetNewItemInitialInventoryPos( HNewItemRequest handle, uint32 unInventoryPos ) = 0;
	virtual bool SetNewItemInitialQuantity( HNewItemRequest handle, uint32 unQuantity ) = 0;
	virtual bool AddNewItemCriteria( HNewItemRequest handle, const char *pchField, EItemCriteriaOperator eOperator, float flValue, bool bRequired ) = 0;
	virtual bool AddNewItemCriteria( HNewItemRequest handle, const char *pchField, EItemCriteriaOperator eOperator, const char *pchValue, bool bRequired ) = 0;
	virtual SteamAPICall_t SendNewItemRequest( HNewItemRequest handle ) = 0;
	virtual SteamAPICall_t GrantItemToUser( uint64 ulItemID, CSteamID steamIDRecipient ) = 0;
	virtual SteamAPICall_t DeleteTemporaryItem( uint64 ulItemID ) = 0;
	virtual SteamAPICall_t DeleteAllTemporaryItems() = 0;
	virtual SteamAPICall_t UpdateQuantity( uint64 ulItemID, uint32 unNewQuantity ) = 0;
	virtual SteamAPICall_t GetItemBlob( uint64 ulItemID ) = 0;
	virtual SteamAPICall_t SetItemBlob( uint64 ulItemID, const void *pubBlob, uint32 cubBlob ) = 0;
};

// SKYNET spec ..._VERSION004 is sourced from isteamgameserveritems.h
// (class ISteamGameServerItems): the latest unsuffixed class is this layout.
typedef ISteamGameServerItems004 ISteamGameServerItems;

#endif // ISTEAMGAMESERVERITEMS004_H
