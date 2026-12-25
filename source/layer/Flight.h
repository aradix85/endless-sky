/* Flight.h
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

#include "../Command.h"
#include "Lookout.h"
#include "Thing.h"
#include "Wording.h"

#include <string>
#include <vector>

class Engine;
class PlayerInfo;
class System;
class UI;



// The keys of ours in flight, and what the keys of the game choose there. A key works once the engine waits, for only
// then can be read what is there.
class Flight {
public:
	void Press(const Command &command);
	// To be called every frame while the engine waits, also when another screen lies over space. What there is to say.
	std::vector<std::string> Step(Engine &engine, PlayerInfo &player, UI &ui, bool isOnTop, const Wording::Words &words);


private:
	// Do what this command asks: look around, or go there.
	std::string Follow(const Command &command, const std::vector<Thing> &things, Engine &engine, PlayerInfo &player,
		UI &ui, const Wording::Words &words);


private:
	Lookout lookout;
	// The key that was pressed since the engine waited last, and where the ship was then and what it had chosen.
	Command pressed;
	const System *system = nullptr;
	std::vector<const void *> chosen;
};
