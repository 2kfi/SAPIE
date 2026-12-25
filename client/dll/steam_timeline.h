#pragma once
﻿/* Copyright (C) 2019 Mr Goldberg
   This file is part of the Goldberg Emulator

   The Goldberg Emulator is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 3 of the License, or (at your option) any later version.

   The Goldberg Emulator is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#ifndef __INCLUDED_STEAM_TIMELINE_H__
#define __INCLUDED_STEAM_TIMELINE_H__

#include "base.h"

// Minimal SteamTimeline stub (SKYNET: STEAMTIMELINE_INTERFACE_V001-V004).
// NOTE: The vendored SDK in this tree does not ship an ISteamTimeline header,
// so this class intentionally does NOT inherit from an SDK interface and is not
// wired into Steam_Client / dll.cpp. It exists as shipped source coverage and a
// safe landing spot for future wiring once an ISteamTimeline definition is
// available. Method names mirror the SKYNET specs; SDK-specific enum/handle
// types are represented as plain primitives to avoid a hard SDK dependency.
class Steam_Timeline
{
public:
    Steam_Timeline()
    {
    }

    ~Steam_Timeline()
    {
    }

    // v001
    void SetTimelineStateDescription( const char *pchDescription, float flTimeDelta )
    {
        PRINT_DEBUG("Steam_Timeline::SetTimelineStateDescription\n");
    }

    void ClearTimelineStateDescription( float flTimeDelta )
    {
        PRINT_DEBUG("Steam_Timeline::ClearTimelineStateDescription\n");
    }

    void AddTimelineEvent( const char *pchIcon, const char *pchTitle, const char *pchDescription, uint32 unPriority, float flStartOffsetSeconds, float flDurationSeconds, int ePossibleClip )
    {
        PRINT_DEBUG("Steam_Timeline::AddTimelineEvent\n");
    }

    // v002+ (v001 name was SetTimelineStateDescription / ClearTimelineStateDescription)
    void SetTimelineTooltip( const char *pchDescription, float flTimeDelta )
    {
        PRINT_DEBUG("Steam_Timeline::SetTimelineTooltip\n");
    }

    void ClearTimelineTooltip( float flTimeDelta )
    {
        PRINT_DEBUG("Steam_Timeline::ClearTimelineTooltip\n");
    }

    void SetTimelineGameMode( int eMode )
    {
        PRINT_DEBUG("Steam_Timeline::SetTimelineGameMode\n");
    }

    // v002/v003 event shape (returns TimelineEventHandle_t in SDK)
    uint64 AddTimelineEvent_v2( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDurationSeconds, int ePossibleClip )
    {
        PRINT_DEBUG("Steam_Timeline::AddTimelineEvent_v2\n");
        return 0;
    }

    void RemoveTimelineEvent( uint64 ulEvent )
    {
        PRINT_DEBUG("Steam_Timeline::RemoveTimelineEvent\n");
    }

    // v004 event API
    uint64 AddInstantaneousTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, int ePossibleClip )
    {
        PRINT_DEBUG("Steam_Timeline::AddInstantaneousTimelineEvent\n");
        return 0;
    }

    uint64 AddRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unIconPriority, float flStartOffsetSeconds, float flDuration, int ePossibleClip )
    {
        PRINT_DEBUG("Steam_Timeline::AddRangeTimelineEvent\n");
        return 0;
    }

    uint64 StartRangeTimelineEvent( const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, float flStartOffsetSeconds, int ePossibleClip )
    {
        PRINT_DEBUG("Steam_Timeline::StartRangeTimelineEvent\n");
        return 0;
    }

    void UpdateRangeTimelineEvent( uint64 ulEvent, const char *pchTitle, const char *pchDescription, const char *pchIcon, uint32 unPriority, int ePossibleClip )
    {
        PRINT_DEBUG("Steam_Timeline::UpdateRangeTimelineEvent\n");
    }

    void EndRangeTimelineEvent( uint64 ulEvent, float flEndOffsetSeconds )
    {
        PRINT_DEBUG("Steam_Timeline::EndRangeTimelineEvent\n");
    }

    // Recording / phase queries (SteamAPICall_t in SDK)
    uint64 DoesEventRecordingExist( uint64 ulEvent )
    {
        PRINT_DEBUG("Steam_Timeline::DoesEventRecordingExist\n");
        return 0;
    }

    void StartGamePhase()
    {
        PRINT_DEBUG("Steam_Timeline::StartGamePhase\n");
    }

    void EndGamePhase()
    {
        PRINT_DEBUG("Steam_Timeline::EndGamePhase\n");
    }

    void SetGamePhaseID( const char *pchPhaseID )
    {
        PRINT_DEBUG("Steam_Timeline::SetGamePhaseID\n");
    }

    uint64 DoesGamePhaseRecordingExist( const char *pchPhaseID )
    {
        PRINT_DEBUG("Steam_Timeline::DoesGamePhaseRecordingExist\n");
        return 0;
    }

    void AddGamePhaseTag( const char *pchTagName, const char *pchTagIcon, const char *pchTagGroup, uint32 unPriority )
    {
        PRINT_DEBUG("Steam_Timeline::AddGamePhaseTag\n");
    }

    void SetGamePhaseAttribute( const char *pchAttributeGroup, const char *pchAttributeValue, uint32 unPriority )
    {
        PRINT_DEBUG("Steam_Timeline::SetGamePhaseAttribute\n");
    }

    void OpenOverlayToGamePhase( const char *pchPhaseID )
    {
        PRINT_DEBUG("Steam_Timeline::OpenOverlayToGamePhase\n");
    }

    void OpenOverlayToTimelineEvent( const uint64 ulEvent )
    {
        PRINT_DEBUG("Steam_Timeline::OpenOverlayToTimelineEvent\n");
    }

    // Mentioned in SKYNET coverage notes; not present in v001-v004 specs but kept
    // as a harmless no-op for forward-compatibility if later wired.
    void ApplyWallClockTimelineState()
    {
        PRINT_DEBUG("Steam_Timeline::ApplyWallClockTimelineState\n");
    }
};

#endif // __INCLUDED_STEAM_TIMELINE_H__
