#include "steam_timeline_legacy.h"

void Steam_Timeline_Legacy001::SetTimelineStateDescription( const char *pchDescription, float flTimeDelta ) {  }
void Steam_Timeline_Legacy001::ClearTimelineStateDescription( float flTimeDelta ) {  }
void Steam_Timeline_Legacy001::AddTimelineEvent( const char *pchIcon, const char *pchTitle, const char *pchDescription, uint32 unPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip ) {  }
void Steam_Timeline_Legacy001::SetTimelineGameMode( ETimelineGameMode eMode ) {  }

void Steam_Timeline_Legacy002::SetTimelineTooltip( const char *pchDescription, float flTimeDelta ) {  }
void Steam_Timeline_Legacy002::ClearTimelineTooltip( float flTimeDelta ) {  }
void Steam_Timeline_Legacy002::SetTimelineGameMode( ETimelineGameMode eMode ) {  }
TimelineEventHandle_t Steam_Timeline_Legacy002::AddTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip ) { return 0; }
uint32 Steam_Timeline_Legacy002::unknown_ret0_1() { return 0; }
uint32 Steam_Timeline_Legacy002::unknown_ret0_2() { return 0; }
void Steam_Timeline_Legacy002::unknown_nop_3() {  }
void Steam_Timeline_Legacy002::RemoveTimelineEvent( TimelineEventHandle_t ulEvent ) {  }
void Steam_Timeline_Legacy002::unknown_nop_4() {  }
void Steam_Timeline_Legacy002::unknown_nop_5() {  }
void Steam_Timeline_Legacy002::unknown_nop_6() {  }
SteamAPICall_t Steam_Timeline_Legacy002::DoesEventRecordingExist( TimelineEventHandle_t ulEvent ) { return k_uAPICallInvalid; }
void Steam_Timeline_Legacy002::StartGamePhase() {  }
void Steam_Timeline_Legacy002::unknown_nop_7() {  }
void Steam_Timeline_Legacy002::EndGamePhase() {  }
void Steam_Timeline_Legacy002::SetGamePhaseID( const char *pchPhaseID ) {  }
SteamAPICall_t Steam_Timeline_Legacy002::DoesGamePhaseRecordingExist( const char *pchPhaseID ) { return k_uAPICallInvalid; }
void Steam_Timeline_Legacy002::AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority ) {  }
void Steam_Timeline_Legacy002::OpenOverlayToGamePhase( const char *pchPhaseID ) {  }
void Steam_Timeline_Legacy002::OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent ) {  }

void Steam_Timeline_Legacy003::SetTimelineTooltip( const char *pchDescription, float flTimeDelta ) {  }
void Steam_Timeline_Legacy003::ClearTimelineTooltip( float flTimeDelta ) {  }
void Steam_Timeline_Legacy003::SetTimelineGameMode( ETimelineGameMode eMode ) {  }
TimelineEventHandle_t Steam_Timeline_Legacy003::AddTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip ) { return 0; }
uint32 Steam_Timeline_Legacy003::unknown_ret0_1() { return 0; }
uint32 Steam_Timeline_Legacy003::unknown_ret0_2() { return 0; }
void Steam_Timeline_Legacy003::unknown_nop_3() {  }
void Steam_Timeline_Legacy003::RemoveTimelineEvent( TimelineEventHandle_t ulEvent ) {  }
void Steam_Timeline_Legacy003::unknown_nop_4() {  }
void Steam_Timeline_Legacy003::unknown_nop_5() {  }
void Steam_Timeline_Legacy003::unknown_nop_6() {  }
SteamAPICall_t Steam_Timeline_Legacy003::DoesEventRecordingExist( TimelineEventHandle_t ulEvent ) { return k_uAPICallInvalid; }
void Steam_Timeline_Legacy003::StartGamePhase() {  }
void Steam_Timeline_Legacy003::EndGamePhase() {  }
void Steam_Timeline_Legacy003::SetGamePhaseID( const char *pchPhaseID ) {  }
SteamAPICall_t Steam_Timeline_Legacy003::DoesGamePhaseRecordingExist( const char *pchPhaseID ) { return k_uAPICallInvalid; }
void Steam_Timeline_Legacy003::AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority ) {  }
void Steam_Timeline_Legacy003::SetGamePhaseAttribute( const char *pchAttributeGroup, const char *pchAttributeValue, uint32 unPriority ) {  }
void Steam_Timeline_Legacy003::OpenOverlayToGamePhase( const char *pchPhaseID ) {  }
void Steam_Timeline_Legacy003::OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent ) {  }

void Steam_Timeline_Legacy004::SetTimelineTooltip( const char *pchDescription, float flTimeDelta ) {  }
void Steam_Timeline_Legacy004::ClearTimelineTooltip( float flTimeDelta ) {  }
void Steam_Timeline_Legacy004::SetTimelineGameMode( ETimelineGameMode eMode ) {  }
TimelineEventHandle_t Steam_Timeline_Legacy004::AddInstantaneousTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, ETimelineEventClipPriority ePossibleClip ) { return 0; }
TimelineEventHandle_t Steam_Timeline_Legacy004::AddRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDuration, ETimelineEventClipPriority ePossibleClip ) { return 0; }
TimelineEventHandle_t Steam_Timeline_Legacy004::StartRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, float flStartOffsetSeconds, ETimelineEventClipPriority ePossibleClip ) { return 0; }
void Steam_Timeline_Legacy004::UpdateRangeTimelineEvent( TimelineEventHandle_t ulEvent, const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, ETimelineEventClipPriority ePossibleClip ) {  }
void Steam_Timeline_Legacy004::EndRangeTimelineEvent( TimelineEventHandle_t ulEvent, float flEndOffsetSeconds ) {  }
void Steam_Timeline_Legacy004::RemoveTimelineEvent( TimelineEventHandle_t ulEvent ) {  }
SteamAPICall_t Steam_Timeline_Legacy004::DoesEventRecordingExist( TimelineEventHandle_t ulEvent ) { return k_uAPICallInvalid; }
void Steam_Timeline_Legacy004::StartGamePhase() {  }
void Steam_Timeline_Legacy004::EndGamePhase() {  }
void Steam_Timeline_Legacy004::SetGamePhaseID( const char *pchPhaseID ) {  }
SteamAPICall_t Steam_Timeline_Legacy004::DoesGamePhaseRecordingExist( const char *pchPhaseID ) { return k_uAPICallInvalid; }
void Steam_Timeline_Legacy004::AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority ) {  }
void Steam_Timeline_Legacy004::SetGamePhaseAttribute( const char *pchAttributeGroup, const char *pchAttributeValue, uint32 unPriority ) {  }
void Steam_Timeline_Legacy004::OpenOverlayToGamePhase( const char *pchPhaseID ) {  }
void Steam_Timeline_Legacy004::OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent ) {  }
