#ifndef ISTEAMTIMELINE004_H
#define ISTEAMTIMELINE004_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamTimeline004
{
public:
	virtual void SetTimelineTooltip( const char *pchDescription, float flTimeDelta ) = 0;
	virtual void ClearTimelineTooltip( float flTimeDelta ) = 0;
	virtual void SetTimelineGameMode( ETimelineGameMode eMode ) = 0;
	virtual TimelineEventHandle_t AddInstantaneousTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, ETimelineEventClipPriority ePossibleClip ) = 0;
	virtual TimelineEventHandle_t AddRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDuration, ETimelineEventClipPriority ePossibleClip ) = 0;
	virtual TimelineEventHandle_t StartRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, float flStartOffsetSeconds, ETimelineEventClipPriority ePossibleClip ) = 0;
	virtual void UpdateRangeTimelineEvent( TimelineEventHandle_t ulEvent, const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, ETimelineEventClipPriority ePossibleClip ) = 0;
	virtual void EndRangeTimelineEvent( TimelineEventHandle_t ulEvent, float flEndOffsetSeconds ) = 0;
	virtual void RemoveTimelineEvent( TimelineEventHandle_t ulEvent ) = 0;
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
#endif // ISTEAMTIMELINE004_H
