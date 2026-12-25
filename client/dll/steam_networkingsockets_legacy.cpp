#include "steam_networking_sockets.h"
#include "../sdk_includes/steam_api.h"
#include "steam_networkingsockets_legacy.h"

HSteamListenSocket Steam_NetworkingSockets_Legacy010::CreateListenSocketIP( const SteamNetworkingIPAddr &localAddress, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy010::ConnectByIPAddress( const SteamNetworkingIPAddr &address, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
HSteamListenSocket Steam_NetworkingSockets_Legacy010::CreateListenSocketP2P( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy010::ConnectP2P( const SteamNetworkingIdentity &identityRemote, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
EResult Steam_NetworkingSockets_Legacy010::AcceptConnection( HSteamNetConnection hConn ) { return (EResult)0; }
bool Steam_NetworkingSockets_Legacy010::CloseConnection( HSteamNetConnection hPeer, int nReason, const char *pszDebug, bool bEnableLinger ) { return false; }
bool Steam_NetworkingSockets_Legacy010::CloseListenSocket( HSteamListenSocket hSocket ) { return false; }
bool Steam_NetworkingSockets_Legacy010::SetConnectionUserData( HSteamNetConnection hPeer, int64 nUserData ) { return false; }
int64 Steam_NetworkingSockets_Legacy010::GetConnectionUserData( HSteamNetConnection hPeer ) { return 0; }
void Steam_NetworkingSockets_Legacy010::SetConnectionName( HSteamNetConnection hPeer, const char *pszName ) {  }
bool Steam_NetworkingSockets_Legacy010::GetConnectionName( HSteamNetConnection hPeer, char *pszName, int nMaxLen ) { return false; }
EResult Steam_NetworkingSockets_Legacy010::SendMessageToConnection( HSteamNetConnection hConn, const void *pData, uint32 cbData, int nSendFlags, int64 *pOutMessageNumber ) { return (EResult)0; }
void Steam_NetworkingSockets_Legacy010::SendMessages( int nMessages, SteamNetworkingMessage_t *const *pMessages, int64 *pOutMessageNumberOrResult ) {  }
EResult Steam_NetworkingSockets_Legacy010::FlushMessagesOnConnection( HSteamNetConnection hConn ) { return (EResult)0; }
int Steam_NetworkingSockets_Legacy010::ReceiveMessagesOnConnection( HSteamNetConnection hConn, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages ) { return 0; }
bool Steam_NetworkingSockets_Legacy010::GetConnectionInfo( HSteamNetConnection hConn, SteamNetConnectionInfo_t *pInfo ) { return false; }
bool Steam_NetworkingSockets_Legacy010::GetQuickConnectionStatus( HSteamNetConnection hConn, SteamNetworkingQuickConnectionStatus *pStats ) { return false; }
int Steam_NetworkingSockets_Legacy010::GetDetailedConnectionStatus( HSteamNetConnection hConn, char *pszBuf, int cbBuf ) { return 0; }
bool Steam_NetworkingSockets_Legacy010::GetListenSocketAddress( HSteamListenSocket hSocket, SteamNetworkingIPAddr *address ) { return false; }
bool Steam_NetworkingSockets_Legacy010::CreateSocketPair( HSteamNetConnection *pOutConnection1, HSteamNetConnection *pOutConnection2, bool bUseNetworkLoopback, const SteamNetworkingIdentity *pIdentity1, const SteamNetworkingIdentity *pIdentity2 ) { return false; }
bool Steam_NetworkingSockets_Legacy010::GetIdentity( SteamNetworkingIdentity *pIdentity ) { return false; }
ESteamNetworkingAvailability Steam_NetworkingSockets_Legacy010::InitAuthentication() { return (ESteamNetworkingAvailability)0; }
ESteamNetworkingAvailability Steam_NetworkingSockets_Legacy010::GetAuthenticationStatus( SteamNetAuthenticationStatus_t *pDetails ) { return (ESteamNetworkingAvailability)0; }
HSteamNetPollGroup Steam_NetworkingSockets_Legacy010::CreatePollGroup() { return 0; }
bool Steam_NetworkingSockets_Legacy010::DestroyPollGroup( HSteamNetPollGroup hPollGroup ) { return false; }
bool Steam_NetworkingSockets_Legacy010::SetConnectionPollGroup( HSteamNetConnection hConn, HSteamNetPollGroup hPollGroup ) { return false; }
int Steam_NetworkingSockets_Legacy010::ReceiveMessagesOnPollGroup( HSteamNetPollGroup hPollGroup, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages ) { return 0; }
bool Steam_NetworkingSockets_Legacy010::ReceivedRelayAuthTicket( const void *pvTicket, int cbTicket, SteamDatagramRelayAuthTicket *pOutParsedTicket ) { return false; }
int Steam_NetworkingSockets_Legacy010::FindRelayAuthTicketForServer( const SteamNetworkingIdentity &identityGameServer, int nRemoteVirtualPort, SteamDatagramRelayAuthTicket *pOutParsedTicket ) { return 0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy010::ConnectToHostedDedicatedServer( const SteamNetworkingIdentity &identityTarget, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
uint16 Steam_NetworkingSockets_Legacy010::GetHostedDedicatedServerPort() { return 0; }
SteamNetworkingPOPID Steam_NetworkingSockets_Legacy010::GetHostedDedicatedServerPOPID() { return 0; }
EResult Steam_NetworkingSockets_Legacy010::GetHostedDedicatedServerAddress( SteamDatagramHostedAddress *pRouting ) { return (EResult)0; }
HSteamListenSocket Steam_NetworkingSockets_Legacy010::CreateHostedDedicatedServerListenSocket( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
EResult Steam_NetworkingSockets_Legacy010::GetGameCoordinatorServerLogin( SteamDatagramGameCoordinatorServerLogin *pLoginInfo, int *pcbSignedBlob, void *pBlob ) { return (EResult)0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy010::ConnectP2PCustomSignaling( ISteamNetworkingConnectionSignaling *pSignaling, const SteamNetworkingIdentity *pPeerIdentity, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
bool Steam_NetworkingSockets_Legacy010::ReceivedP2PCustomSignal( const void *pMsg, int cbMsg, ISteamNetworkingSignalingRecvContext *pContext ) { return false; }
bool Steam_NetworkingSockets_Legacy010::GetCertificateRequest( int *pcbBlob, void *pBlob, SteamNetworkingErrMsg &errMsg ) { return false; }
bool Steam_NetworkingSockets_Legacy010::SetCertificate( const void *pCertificate, int cbCertificate, SteamNetworkingErrMsg &errMsg ) { return false; }
void Steam_NetworkingSockets_Legacy010::ResetIdentity( const SteamNetworkingIdentity *pIdentity ) {  }
void Steam_NetworkingSockets_Legacy010::RunCallbacks() {  }
bool Steam_NetworkingSockets_Legacy010::BeginAsyncRequestFakeIP( int nNumPorts ) { return false; }
void Steam_NetworkingSockets_Legacy010::GetFakeIP( int idxFirstPort, SteamNetworkingFakeIPResult_t *pInfo ) {  }
HSteamListenSocket Steam_NetworkingSockets_Legacy010::CreateListenSocketP2PFakeIP( int idxFakePort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
EResult Steam_NetworkingSockets_Legacy010::GetRemoteFakeIPForConnection( HSteamNetConnection hConn, SteamNetworkingIPAddr *pOutAddr ) { return (EResult)0; }
ISteamNetworkingFakeUDPPort * Steam_NetworkingSockets_Legacy010::CreateFakeUDPPort( int idxFakeServerPort ) { return NULL; }

HSteamListenSocket Steam_NetworkingSockets_Legacy013::CreateListenSocketIP( const SteamNetworkingIPAddr &localAddress, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy013::ConnectByIPAddress( const SteamNetworkingIPAddr &address, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
HSteamListenSocket Steam_NetworkingSockets_Legacy013::CreateListenSocketP2P( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy013::ConnectP2P( const SteamNetworkingIdentity &identityRemote, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
EResult Steam_NetworkingSockets_Legacy013::AcceptConnection( HSteamNetConnection hConn ) { return (EResult)0; }
bool Steam_NetworkingSockets_Legacy013::CloseConnection( HSteamNetConnection hPeer, int nReason, const char *pszDebug, bool bEnableLinger ) { return false; }
bool Steam_NetworkingSockets_Legacy013::CloseListenSocket( HSteamListenSocket hSocket ) { return false; }
bool Steam_NetworkingSockets_Legacy013::SetConnectionUserData( HSteamNetConnection hPeer, int64 nUserData ) { return false; }
int64 Steam_NetworkingSockets_Legacy013::GetConnectionUserData( HSteamNetConnection hPeer ) { return 0; }
void Steam_NetworkingSockets_Legacy013::SetConnectionName( HSteamNetConnection hPeer, const char *pszName ) {  }
bool Steam_NetworkingSockets_Legacy013::GetConnectionName( HSteamNetConnection hPeer, char *pszName, int nMaxLen ) { return false; }
EResult Steam_NetworkingSockets_Legacy013::SendMessageToConnection( HSteamNetConnection hConn, const void *pData, uint32 cbData, int nSendFlags, int64 *pOutMessageNumber ) { return (EResult)0; }
void Steam_NetworkingSockets_Legacy013::SendMessages( int nMessages, SteamNetworkingMessage_t **pMessages, int64 *pOutMessageNumberOrResult, bool bDeleteFailedMessages ) {  }
EResult Steam_NetworkingSockets_Legacy013::FlushMessagesOnConnection( HSteamNetConnection hConn ) { return (EResult)0; }
int Steam_NetworkingSockets_Legacy013::ReceiveMessagesOnConnection( HSteamNetConnection hConn, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages ) { return 0; }
bool Steam_NetworkingSockets_Legacy013::GetConnectionInfo( HSteamNetConnection hConn, SteamNetConnectionInfo_t *pInfo ) { return false; }
EResult Steam_NetworkingSockets_Legacy013::GetConnectionRealTimeStatus( HSteamNetConnection hConn, SteamNetConnectionRealTimeStatus_t *pStatus, int nLanes, SteamNetConnectionRealTimeLaneStatus_t *pLanes ) { return (EResult)0; }
int Steam_NetworkingSockets_Legacy013::GetDetailedConnectionStatus( HSteamNetConnection hConn, char *pszBuf, int cbBuf ) { return 0; }
bool Steam_NetworkingSockets_Legacy013::GetListenSocketAddress( HSteamListenSocket hSocket, SteamNetworkingIPAddr *address ) { return false; }
bool Steam_NetworkingSockets_Legacy013::CreateSocketPair( HSteamNetConnection *pOutConnection1, HSteamNetConnection *pOutConnection2, bool bUseNetworkLoopback, const SteamNetworkingIdentity *pPeerIdentity1, const SteamNetworkingIdentity *pPeerIdentity2 ) { return false; }
EResult Steam_NetworkingSockets_Legacy013::ConfigureConnectionLanes( HSteamNetConnection hConn, int nNumLanes, const int *pLanePriorities, const uint16 *pLaneWeights ) { return (EResult)0; }
bool Steam_NetworkingSockets_Legacy013::GetIdentity( SteamNetworkingIdentity *pIdentity ) { return false; }
ESteamNetworkingAvailability Steam_NetworkingSockets_Legacy013::InitAuthentication() { return (ESteamNetworkingAvailability)0; }
ESteamNetworkingAvailability Steam_NetworkingSockets_Legacy013::GetAuthenticationStatus( SteamNetAuthenticationStatus_t *pDetails ) { return (ESteamNetworkingAvailability)0; }
HSteamNetPollGroup Steam_NetworkingSockets_Legacy013::CreatePollGroup() { return 0; }
bool Steam_NetworkingSockets_Legacy013::DestroyPollGroup( HSteamNetPollGroup hPollGroup ) { return false; }
bool Steam_NetworkingSockets_Legacy013::SetConnectionPollGroup( HSteamNetConnection hConn, HSteamNetPollGroup hPollGroup ) { return false; }
int Steam_NetworkingSockets_Legacy013::ReceiveMessagesOnPollGroup( HSteamNetPollGroup hPollGroup, SteamNetworkingMessage_t **ppOutMessages, int nMaxMessages ) { return 0; }
bool Steam_NetworkingSockets_Legacy013::ReceivedRelayAuthTicket( const void *pvTicket, int cbTicket, SteamDatagramRelayAuthTicket *pOutParsedTicket ) { return false; }
int Steam_NetworkingSockets_Legacy013::FindRelayAuthTicketForServer( const SteamNetworkingIdentity &identityGameServer, int nRemoteVirtualPort, SteamDatagramRelayAuthTicket *pOutParsedTicket ) { return 0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy013::ConnectToHostedDedicatedServer( const SteamNetworkingIdentity &identityTarget, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
uint16 Steam_NetworkingSockets_Legacy013::GetHostedDedicatedServerPort() { return 0; }
SteamNetworkingPOPID Steam_NetworkingSockets_Legacy013::GetHostedDedicatedServerPOPID() { return 0; }
EResult Steam_NetworkingSockets_Legacy013::GetHostedDedicatedServerAddress( SteamDatagramHostedAddress *pRouting ) { return (EResult)0; }
HSteamListenSocket Steam_NetworkingSockets_Legacy013::CreateHostedDedicatedServerListenSocket( int nLocalVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
EResult Steam_NetworkingSockets_Legacy013::GetGameCoordinatorServerLogin( SteamDatagramGameCoordinatorServerLogin *pLoginInfo, int *pcbSignedBlob, void *pBlob ) { return (EResult)0; }
HSteamNetConnection Steam_NetworkingSockets_Legacy013::ConnectP2PCustomSignaling( ISteamNetworkingConnectionSignaling *pSignaling, const SteamNetworkingIdentity *pPeerIdentity, int nRemoteVirtualPort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
bool Steam_NetworkingSockets_Legacy013::ReceivedP2PCustomSignal( const void *pMsg, int cbMsg, ISteamNetworkingSignalingRecvContext *pContext ) { return false; }
bool Steam_NetworkingSockets_Legacy013::GetCertificateRequest( int *pcbBlob, void *pBlob, SteamNetworkingErrMsg &errMsg ) { return false; }
bool Steam_NetworkingSockets_Legacy013::SetCertificate( const void *pCertificate, int cbCertificate, SteamNetworkingErrMsg &errMsg ) { return false; }
void Steam_NetworkingSockets_Legacy013::ResetIdentity( const SteamNetworkingIdentity *pIdentity ) {  }
void Steam_NetworkingSockets_Legacy013::RunCallbacks() {  }
bool Steam_NetworkingSockets_Legacy013::BeginAsyncRequestFakeIP( int nNumPorts ) { return false; }
void Steam_NetworkingSockets_Legacy013::GetFakeIP( int idxFirstPort, SteamNetworkingFakeIPResult_t *pInfo ) {  }
HSteamListenSocket Steam_NetworkingSockets_Legacy013::CreateListenSocketP2PFakeIP( int idxFakePort, int nOptions, const SteamNetworkingConfigValue_t *pOptions ) { return 0; }
EResult Steam_NetworkingSockets_Legacy013::GetRemoteFakeIPForConnection( HSteamNetConnection hConn, SteamNetworkingIPAddr *pOutAddr ) { return (EResult)0; }
ISteamNetworkingFakeUDPPort * Steam_NetworkingSockets_Legacy013::CreateFakeUDPPort( int idxFakeServerPort ) { return NULL; }
