/* AccessFlight.h
Copyright (c) 2026 by the Endless Sky Accessibility contributors

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include "AccessReader.h"

#include <string>
#include <vector>

class Engine;
class Mission;



// Spaceflight: event-driven announcements (damage, threats), the
// information commands and the audio beacon. All
// functions that read ships must run while the engine's calculation thread is
// idle (inside Accessibility::FlightStep, or after Engine::Wait()).
class AccessFlight {
public:
	static void Step(Engine &engine, bool isActive);

	// Information commands.
	// Spoken heading while turning, and "full speed".
	static void SetMotionAnnouncements(bool on);
	// Combat aim tones toward an enemy target.
	static void SetAimCues(bool on);
	static bool AimCues();
	static bool MotionAnnouncements();
	static std::string Fleet();
	// Add or remove the targeted escort in the selection (keyboard multi-select).
	static std::string ToggleEscort();
	// Select no escorts, so orders go to the whole fleet.
	static std::string ClearEscorts();
	// After a digit the list that Control+Shift+N builds is the group that was chosen.
	static void FollowGroup();
	static std::string ToggleBeacon();
	// Whether a mission still leads somewhere. A failed one stays in the list,
	// but is no reason to go to its destination.
	static bool IsOpen(const Mission &mission);
	static std::string MissionSummary(const Mission &mission, bool accepted = true);
	// The mission's destination compared with the other active missions ("on the
	// way to Sol, for your mission ..."), or an empty string.
	static std::string RouteRelation(const Mission &mission);
};
