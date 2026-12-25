#ifndef ISTEAMCLIENT001_H
#define ISTEAMCLIENT001_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamClient001
{
public:
	// Creates a global instance, owned by the first caller
	virtual HSteamUser CreateGlobalInstance() = 0;
	// Connects to an existing global instance (fails if none)
	virtual HSteamUser ConnectToGlobalInstance() = 0;
	// Creates a private instance for this process
	virtual HSteamUser CreateLocalInstance() = 0;
	// Releases an instance
	virtual void ReleaseInstance( HSteamUser hSteamUser ) = 0;
	// Retrieves the ISteamUser interface
	virtual ISteamUser *GetISteamUser( HSteamUser hSteamUser, const char *pchVersion ) = 0;
	// Retrieves IVAC interface (obsolete)
	virtual void *GetIVAC( HSteamUser hSteamUser ) = 0;
	// Main loop tick
	virtual bool BMainLoop( uint64 time, bool unk ) = 0;
	virtual void Test_SetSpew( const char *unk1, int unk2 ) = 0;
	virtual void Test_SetSpewFunc( void *unk ) = 0;
	virtual void Test_OverrideIPs( uint32 unIPPublic, uint32 unIPPrivate ) = 0;
	virtual void Test_SetServerLoadState( bool unk1, bool unk2 ) = 0;
	virtual void Test_SetStressMode( bool unk ) = 0;
	virtual int  Test_GetStatsVConn() = 0;
};
#endif // ISTEAMCLIENT001_H
