
#ifndef ISTEAMGAMESERVERITEMS001_H
#define ISTEAMGAMESERVERITEMS001_H
#ifdef STEAM_WIN32
#pragma once
#endif

#include "steam_api_common.h"

// Item types shared by ISteamGameServerItems* / ISteamUserItems*.
// Not defined anywhere else in sdk_includes; primitive aliases keep the
// ABI size (int32 enum / uint32 handle) without inventing enum values.
// The STEAM_ITEMS_TYPES_DEFINED guard lets a future real definition win.
#ifndef STEAM_ITEMS_TYPES_DEFINED
#define STEAM_ITEMS_TYPES_DEFINED
typedef int32 EItemQuality;
typedef int32 EItemCriteriaOperator;
typedef uint32 HNewItemRequest;
const HNewItemRequest k_HNewItemRequestInvalid = 0;
#endif

class ISteamGameServerItems001
{
public:
	virtual void LoadItems_old( CSteamID ownerID ) = 0;
	virtual void GetItemCount_old( CSteamID ownerID ) = 0;
	virtual bool GetItemIterative( CSteamID ownerID, uint32 iIndex, uint64 *pulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punAttributeCount ) = 0;
	virtual bool GetItemByID( uint64 ulItemID, uint32 *punItemDefIndex, uint32 *punItemLevel, EItemQuality *peQuality, uint32 *punInventoryPos, uint32 *punAttributeCount ) = 0;
	virtual bool GetItemAttribute( uint64 ulItemID, uint32 unAttributeIndex, uint32 *punAttributeDefIndex, float *pflAttributeValue ) = 0;
	virtual HNewItemRequest CreateNewItemRequest( CSteamID steamID, uint32 unItemLevel, EItemQuality eQuality ) = 0;
	virtual bool AddNewItemCriteria( HNewItemRequest handle, const char *pchField, EItemCriteriaOperator eOperator, float flValue, bool bRequired ) = 0;
	virtual bool AddNewItemCriteria( HNewItemRequest handle, const char *pchField, EItemCriteriaOperator eOperator, const char *pchValue, bool bRequired ) = 0;
	virtual void SendNewItemRequest_old( HNewItemRequest handle ) = 0;
};

#endif // ISTEAMGAMESERVERITEMS001_H
