#ifndef SAPIE_TIMELINE_LEGACY_H
#define SAPIE_TIMELINE_LEGACY_H
#include "steam_timeline.h"
#include "../sdk_includes/isteamtimeline001.h"
#include "../sdk_includes/isteamtimeline002.h"
#include "../sdk_includes/isteamtimeline003.h"
#include "../sdk_includes/isteamtimeline004.h"

class Steam_Timeline_Legacy001 : public ISteamTimeline001 {
    Steam_Timeline *real;
public:
    explicit Steam_Timeline_Legacy001(Steam_Timeline *r) : real(r) {}
    void SetTimelineStateDescription( const char *pchDescription, float flTimeDelta );
    void ClearTimelineStateDescription( float flTimeDelta );
    void AddTimelineEvent( const char *pchIcon, const char *pchTitle, const char *pchDescription, uint32 unPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip );
    void SetTimelineGameMode( ETimelineGameMode eMode );
};

class Steam_Timeline_Legacy002 : public ISteamTimeline002 {
    Steam_Timeline *real;
public:
    explicit Steam_Timeline_Legacy002(Steam_Timeline *r) : real(r) {}
    void SetTimelineTooltip( const char *pchDescription, float flTimeDelta );
    void ClearTimelineTooltip( float flTimeDelta );
    void SetTimelineGameMode( ETimelineGameMode eMode );
    TimelineEventHandle_t AddTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip );
    uint32 unknown_ret0_1();
    uint32 unknown_ret0_2();
    void unknown_nop_3();
    void RemoveTimelineEvent( TimelineEventHandle_t ulEvent );
    void unknown_nop_4();
    void unknown_nop_5();
    void unknown_nop_6();
    SteamAPICall_t DoesEventRecordingExist( TimelineEventHandle_t ulEvent );
    void StartGamePhase();
    void unknown_nop_7();
    void EndGamePhase();
    void SetGamePhaseID( const char *pchPhaseID );
    SteamAPICall_t DoesGamePhaseRecordingExist( const char *pchPhaseID );
    void AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority );
    void OpenOverlayToGamePhase( const char *pchPhaseID );
    void OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent );
};

class Steam_Timeline_Legacy003 : public ISteamTimeline003 {
    Steam_Timeline *real;
public:
    explicit Steam_Timeline_Legacy003(Steam_Timeline *r) : real(r) {}
    void SetTimelineTooltip( const char *pchDescription, float flTimeDelta );
    void ClearTimelineTooltip( float flTimeDelta );
    void SetTimelineGameMode( ETimelineGameMode eMode );
    TimelineEventHandle_t AddTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip );
    uint32 unknown_ret0_1();
    uint32 unknown_ret0_2();
    void unknown_nop_3();
    void RemoveTimelineEvent( TimelineEventHandle_t ulEvent );
    void unknown_nop_4();
    void unknown_nop_5();
    void unknown_nop_6();
    SteamAPICall_t DoesEventRecordingExist( TimelineEventHandle_t ulEvent );
    void StartGamePhase();
    void EndGamePhase();
    void SetGamePhaseID( const char *pchPhaseID );
    SteamAPICall_t DoesGamePhaseRecordingExist( const char *pchPhaseID );
    void AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority );
    void SetGamePhaseAttribute( const char *pchAttributeGroup, const char *pchAttributeValue, uint32 unPriority );
    void OpenOverlayToGamePhase( const char *pchPhaseID );
    void OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent );
};

class Steam_Timeline_Legacy004 : public ISteamTimeline004 {
    Steam_Timeline *real;
public:
    explicit Steam_Timeline_Legacy004(Steam_Timeline *r) : real(r) {}
    void SetTimelineTooltip( const char *pchDescription, float flTimeDelta );
    void ClearTimelineTooltip( float flTimeDelta );
    void SetTimelineGameMode( ETimelineGameMode eMode );
    TimelineEventHandle_t AddInstantaneousTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, ETimelineEventClipPriority ePossibleClip );
    TimelineEventHandle_t AddRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDuration, ETimelineEventClipPriority ePossibleClip );
    TimelineEventHandle_t StartRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, float flStartOffsetSeconds, ETimelineEventClipPriority ePossibleClip );
    void UpdateRangeTimelineEvent( TimelineEventHandle_t ulEvent, const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, ETimelineEventClipPriority ePossibleClip );
    void EndRangeTimelineEvent( TimelineEventHandle_t ulEvent, float flEndOffsetSeconds );
    void RemoveTimelineEvent( TimelineEventHandle_t ulEvent );
    SteamAPICall_t DoesEventRecordingExist( TimelineEventHandle_t ulEvent );
    void StartGamePhase();
    void EndGamePhase();
    void SetGamePhaseID( const char *pchPhaseID );
    SteamAPICall_t DoesGamePhaseRecordingExist( const char *pchPhaseID );
    void AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority );
    void SetGamePhaseAttribute( const char *pchAttributeGroup, const char *pchAttributeValue, uint32 unPriority );
    void OpenOverlayToGamePhase( const char *pchPhaseID );
    void OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent );
};

#endif // SAPIE_TIMELINE_LEGACY_H