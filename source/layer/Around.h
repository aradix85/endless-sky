/* Around.h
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

#include "Thing.h"
#include "Wording.h"

#include <string>
#include <vector>

class Engine;
class PlayerInfo;
class Ship;



// What is in space around the ship of the player, as far as the player may know it: what the game draws, on the picture
// or on the radar, and what it tells of a thing that is chosen. To be read only while the engine waits.
class Around {
public:
	static std::vector<Thing> Look(const Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// The ship, the asteroid and the place to land that the player has chosen, and the system for the next jump; nothing
	// for what is not there.
	static std::vector<const void *> Chosen(const PlayerInfo &player);
	static const std::string &NameOf(const Ship &ship);
};
