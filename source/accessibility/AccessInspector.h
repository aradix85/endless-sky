/* AccessInspector.h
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

#include "../MissionPanel.h"
#include "../Panel.h"

#include <list>
#include <memory>



// Read-only (and, for the review cursor, carefully limited) access to the
// private state of game classes. Every class that needs to be inspected
// declares "friend class AccessInspector", so the accessibility layer never
// needs to change how those classes work.
class AccessInspector {
public:
	// Missions.
	static const std::list<Mission> &Available(const MissionPanel &p) { return p.available; }
	static const std::list<Mission> &Accepted(const MissionPanel &p) { return p.accepted; }
	static std::list<Mission>::const_iterator AvailableIt(const MissionPanel &p) { return p.availableIt; }
	static std::list<Mission>::const_iterator AcceptedIt(const MissionPanel &p) { return p.acceptedIt; }
	static bool CanAccept(const MissionPanel &p) { return p.CanAccept(); }
};
