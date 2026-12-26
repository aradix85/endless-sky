/* AccessMissions.h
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

#include <string>

class Mission;



// What a mission asks, for the job board and the list of active missions.
class AccessMissions {
public:
	// Whether a mission still leads somewhere. A failed one stays in the list,
	// but is no reason to go to its destination.
	static bool IsOpen(const Mission &mission);
	static std::string MissionSummary(const Mission &mission, bool accepted = true);
	// The mission's destination compared with the other active missions ("on the
	// way to Sol, for your mission ..."), or an empty string.
	static std::string RouteRelation(const Mission &mission);
};
