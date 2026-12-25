#ifndef ISTEAMTIMELINE003_H
#define ISTEAMTIMELINE003_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamTimeline003
{
public:
	virtual void SetTimelineTooltip( const char *pchDescription, float flTimeDelta ) = 0;
	virtual void ClearTimelineTooltip( float flTimeDelta ) = 0;
	virtual void SetTimelineGameMode( ETimelineGameMode eMode ) = 0;
	virtual TimelineEventHandle_t AddTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDurationSeconds, ETimelineEventClipPriority ePossibleClip ) = 0;
	virtual uint32 unknown_ret0_1() = 0;
	virtual uint32 unknown_ret0_2() = 0;
	virtual void unknown_nop_3() = 0;
	virtual void RemoveTimelineEvent( TimelineEventHandle_t ulEvent ) = 0;
	virtual void unknown_nop_4() = 0;
	virtual void unknown_nop_5() = 0;
	virtual void unknown_nop_6() = 0;
	virtual SteamAPICall_t DoesEventRecordingExist( TimelineEventHandle_t ulEvent ) = 0;
	virtual void StartGamePhase() = 0;
	virtual void EndGamePhase() = 0;
	virtual void SetGamePhaseID( const char *pchPhaseID ) = 0;
	virtual SteamAPICall_t DoesGamePhaseRecordingExist( const char *pchPhaseID ) = 0;
	virtual void AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority ) = 0;
	virtual void SetGamePhaseAttribute( const char *pchAttributeGroup, const char *pchAttributeValue, uint32 unPriority ) = 0;
	virtual void OpenOverlayToGamePhase( const char *pchPhaseID ) = 0;
	virtual void OpenOverlayToTimelineEvent( const TimelineEventHandle_t ulEvent ) = 0;
};
#endif // ISTEAMTIMELINE003_H
