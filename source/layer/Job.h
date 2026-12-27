/* Job.h
Copyright (c) 2026 by aradix85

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

#include "Trail.h"
#include "Wording.h"

#include <string>
#include <vector>

class DistanceMap;
class Mission;
class PlayerInfo;



// One mission of the player, or one on offer: what it asks and what it gives, in words. The distances are those from
// where the player is.
class Job {
public:
	Job(const Mission &mission, const PlayerInfo &player, const DistanceMap &distance, const Wording::Words &words);

	// Whether it still leads somewhere.
	static bool IsOpen(const Mission &mission);
	// Where the player has to come before its end.
	static std::vector<Trail::Place> Stops(const Mission &mission);

	// What it asks of the player at this place, with its name; or nothing. And how much time there is for it, with what
	// the trip leaves of that where the game knows how long it takes.
	std::string Task(const Trail::Place &place) const;
	std::string Deadline() const;


private:
	const Mission &mission;
	const PlayerInfo &player;
	const DistanceMap &distance;
	const Wording::Words &words;
};
