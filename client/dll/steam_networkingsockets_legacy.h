#ifndef SAPIE_NETWORKINGSOCKETS_LEGACY_H
#define SAPIE_NETWORKINGSOCKETS_LEGACY_H
#include "steam_networking_sockets.h"
#include "../sdk_includes/isteamnetworkingsockets010.h"
#include "../sdk_includes/isteamnetworkingsockets013.h"

class Steam_NetworkingSockets_Legacy010 : public ISteamNetworkingSockets010 {
    Steam_Networking_Sockets *real;
public:
    explicit Steam_NetworkingSockets_Legacy010(Steam_Networking_Sockets *r) : real(r) {}
    HSteamListenSocket CreateListenSocketIP( const SteamNetworkingIPAddr &localAddress, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    HSteamNetConnection ConnectByIPAddress( const SteamNetworkingIPAddr &address, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    HSteamListenSocket CreateListenSocketP2P( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    HSteamNetConnection ConnectP2P( const SteamNetworkingIdentity &identityRemote, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    EResult AcceptConnection( HSteamNetConnection hConn );
    bool CloseConnection( HSteamNetConnection hPeer, int nReason, const char *pszDebug, bool bEnableLinger );
    bool CloseListenSocket( HSteamListenSocket hSocket );
    bool SetConnectionUserData( HSteamNetConnection hPeer, int64 nUserData );
    int64 GetConnectionUserData( HSteamNetConnection hPeer );
    void SetConnectionName( HSteamNetConnection hPeer, const char *pszName );
    bool GetConnectionName( HSteamNetConnection hPeer, char *pszName, int nMaxLen );
    EResult SendMessageToConnection( HSteamNetConnection hConn, const void *pData, uint32 cbData, int nSendFlags, int64 *pOutMessageNumber );
    void SendMessages( int nMessages, SteamNetworkingMessage_t *const *pMessages, int64 *pOutMessageNumberOrResult );
    EResult FlushMessagesOnConnection( HSteamNetConnection hConn );
    int ReceiveMessagesOnConnection( HSteamNetConnection hConn, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages );
    bool GetConnectionInfo( HSteamNetConnection hConn, SteamNetConnectionInfo_t *pInfo );
    bool GetQuickConnectionStatus( HSteamNetConnection hConn, SteamNetworkingQuickConnectionStatus *pStats );
    int GetDetailedConnectionStatus( HSteamNetConnection hConn, char *pszBuf, int cbBuf );
    bool GetListenSocketAddress( HSteamListenSocket hSocket, SteamNetworkingIPAddr *address );
    bool CreateSocketPair( HSteamNetConnection *pOutConnection1, HSteamNetConnection *pOutConnection2, bool bUseNetworkLoopback, const SteamNetworkingIdentity *pIdentity1, const SteamNetworkingIdentity *pIdentity2 );
    bool GetIdentity( SteamNetworkingIdentity *pIdentity );
    ESteamNetworkingAvailability InitAuthentication();
    ESteamNetworkingAvailability GetAuthenticationStatus( SteamNetAuthenticationStatus_t *pDetails );
    HSteamNetPollGroup CreatePollGroup();
    bool DestroyPollGroup( HSteamNetPollGroup hPollGroup );
    bool SetConnectionPollGroup( HSteamNetConnection hConn, HSteamNetPollGroup hPollGroup );
    int ReceiveMessagesOnPollGroup( HSteamNetPollGroup hPollGroup, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages );
    bool ReceivedRelayAuthTicket( const void *pvTicket, int cbTicket, SteamDatagramRelayAuthTicket *pOutParsedTicket );
    int FindRelayAuthTicketForServer( const SteamNetworkingIdentity &identityGameServer, int nRemoteVirtualPort, SteamDatagramRelayAuthTicket *pOutParsedTicket );
    HSteamNetConnection ConnectToHostedDedicatedServer( const SteamNetworkingIdentity &identityTarget, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    uint16 GetHostedDedicatedServerPort();
    SteamNetworkingPOPID GetHostedDedicatedServerPOPID();
    EResult GetHostedDedicatedServerAddress( SteamDatagramHostedAddress *pRouting );
    HSteamListenSocket CreateHostedDedicatedServerListenSocket( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    EResult GetGameCoordinatorServerLogin( SteamDatagramGameCoordinatorServerLogin *pLoginInfo, int *pcbSignedBlob, void *pBlob );
    HSteamNetConnection ConnectP2PCustomSignaling( ISteamNetworkingConnectionSignaling *pSignaling, const SteamNetworkingIdentity *pPeerIdentity, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    bool ReceivedP2PCustomSignal( const void *pMsg, int cbMsg, ISteamNetworkingSignalingRecvContext *pContext );
    bool GetCertificateRequest( int *pcbBlob, void *pBlob, SteamNetworkingErrMsg &errMsg );
    bool SetCertificate( const void *pCertificate, int cbCertificate, SteamNetworkingErrMsg &errMsg );
    void ResetIdentity( const SteamNetworkingIdentity *pIdentity );
    void RunCallbacks();
    bool BeginAsyncRequestFakeIP( int nNumPorts );
    void GetFakeIP( int idxFirstPort, SteamNetworkingFakeIPResult_t *pInfo );
    HSteamListenSocket CreateListenSocketP2PFakeIP( int idxFakePort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    EResult GetRemoteFakeIPForConnection( HSteamNetConnection hConn, SteamNetworkingIPAddr *pOutAddr );
    ISteamNetworkingFakeUDPPort * CreateFakeUDPPort( int idxFakeServerPort );
};

class Steam_NetworkingSockets_Legacy013 : public ISteamNetworkingSockets013 {
    Steam_Networking_Sockets *real;
public:
    explicit Steam_NetworkingSockets_Legacy013(Steam_Networking_Sockets *r) : real(r) {}
    HSteamListenSocket CreateListenSocketIP( const SteamNetworkingIPAddr &localAddress, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    HSteamNetConnection ConnectByIPAddress( const SteamNetworkingIPAddr &address, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    HSteamListenSocket CreateListenSocketP2P( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    HSteamNetConnection ConnectP2P( const SteamNetworkingIdentity &identityRemote, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    EResult AcceptConnection( HSteamNetConnection hConn );
    bool CloseConnection( HSteamNetConnection hPeer, int nReason, const char *pszDebug, bool bEnableLinger );
    bool CloseListenSocket( HSteamListenSocket hSocket );
    bool SetConnectionUserData( HSteamNetConnection hPeer, int64 nUserData );
    int64 GetConnectionUserData( HSteamNetConnection hPeer );
    void SetConnectionName( HSteamNetConnection hPeer, const char *pszName );
    bool GetConnectionName( HSteamNetConnection hPeer, char *pszName, int nMaxLen );
    EResult SendMessageToConnection( HSteamNetConnection hConn, const void *pData, uint32 cbData, int nSendFlags, int64 *pOutMessageNumber );
    void SendMessages( int nMessages, SteamNetworkingMessage_t **pMessages, int64 *pOutMessageNumberOrResult, bool bDeleteFailedMessages );
    EResult FlushMessagesOnConnection( HSteamNetConnection hConn );
    int ReceiveMessagesOnConnection( HSteamNetConnection hConn, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages );
    bool GetConnectionInfo( HSteamNetConnection hConn, SteamNetConnectionInfo_t *pInfo );
    EResult GetConnectionRealTimeStatus( HSteamNetConnection hConn, SteamNetConnectionRealTimeStatus_t *pStatus, int nLanes, SteamNetConnectionRealTimeLaneStatus_t *pLanes );
    int GetDetailedConnectionStatus( HSteamNetConnection hConn, char *pszBuf, int cbBuf );
    bool GetListenSocketAddress( HSteamListenSocket hSocket, SteamNetworkingIPAddr *address );
    bool CreateSocketPair( HSteamNetConnection *pOutConnection1, HSteamNetConnection *pOutConnection2, bool bUseNetworkLoopback, const SteamNetworkingIdentity *pPeerIdentity1, const SteamNetworkingIdentity *pPeerIdentity2 );
    EResult ConfigureConnectionLanes( HSteamNetConnection hConn, int nNumLanes, const int *pLanePriorities, const uint16 *pLaneWeights );
    bool GetIdentity( SteamNetworkingIdentity *pIdentity );
    ESteamNetworkingAvailability InitAuthentication();
    ESteamNetworkingAvailability GetAuthenticationStatus( SteamNetAuthenticationStatus_t *pDetails );
    HSteamNetPollGroup CreatePollGroup();
    bool DestroyPollGroup( HSteamNetPollGroup hPollGroup );
    bool SetConnectionPollGroup( HSteamNetConnection hConn, HSteamNetPollGroup hPollGroup );
    int ReceiveMessagesOnPollGroup( HSteamNetPollGroup hPollGroup, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages );
    bool ReceivedRelayAuthTicket( const void *pvTicket, int cbTicket, SteamDatagramRelayAuthTicket *pOutParsedTicket );
    int FindRelayAuthTicketForServer( const SteamNetworkingIdentity &identityGameServer, int nRemoteVirtualPort, SteamDatagramRelayAuthTicket *pOutParsedTicket );
    HSteamNetConnection ConnectToHostedDedicatedServer( const SteamNetworkingIdentity &identityTarget, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    uint16 GetHostedDedicatedServerPort();
    SteamNetworkingPOPID GetHostedDedicatedServerPOPID();
    EResult GetHostedDedicatedServerAddress( SteamDatagramHostedAddress *pRouting );
    HSteamListenSocket CreateHostedDedicatedServerListenSocket( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    EResult GetGameCoordinatorServerLogin( SteamDatagramGameCoordinatorServerLogin *pLoginInfo, int *pcbSignedBlob, void *pBlob );
    HSteamNetConnection ConnectP2PCustomSignaling( ISteamNetworkingConnectionSignaling *pSignaling, const SteamNetworkingIdentity *pPeerIdentity, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    bool ReceivedP2PCustomSignal( const void *pMsg, int cbMsg, ISteamNetworkingSignalingRecvContext *pContext );
    bool GetCertificateRequest( int *pcbBlob, void *pBlob, SteamNetworkingErrMsg &errMsg );
    bool SetCertificate( const void *pCertificate, int cbCertificate, SteamNetworkingErrMsg &errMsg );
    void ResetIdentity( const SteamNetworkingIdentity *pIdentity );
    void RunCallbacks();
    bool BeginAsyncRequestFakeIP( int nNumPorts );
    void GetFakeIP( int idxFirstPort, SteamNetworkingFakeIPResult_t *pInfo );
    HSteamListenSocket CreateListenSocketP2PFakeIP( int idxFakePort, int nOptions, const SteamNetworkingConfigValue_t *pOptions );
    EResult GetRemoteFakeIPForConnection( HSteamNetConnection hConn, SteamNetworkingIPAddr *pOutAddr );
    ISteamNetworkingFakeUDPPort * CreateFakeUDPPort( int idxFakeServerPort );
};

#endif // SAPIE_NETWORKINGSOCKETS_LEGACY_H