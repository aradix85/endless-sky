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
#include "Outcome.h"
#include "Wording.h"

#include <string>
#include <vector>

class Engine;
class PlayerInfo;
class System;



// The keys in flight: ours do what they ask, and of those of the game is said what they choose, or that nothing comes
// of them. A key of ours works once the engine waits, for only then can be read what is there.
class Flight {
public:
	void Press(const Command &command);
	// The game got a key that is not held.
	void Passed();
	// Another screen has the keys now, or space has them again.
	void Open();
	// To be called every frame while the engine waits, also when another screen lies over space. What there is to say;
	// whether something else was said since the last key; and what the game is to show next, for Enter on a friend.
	std::vector<std::string> Step(Engine &engine, PlayerInfo &player, Command &show, bool isOnTop, bool isAnswered,
		const Wording::Words &words);


private:
	static Outcome::State Now(Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// Do what this command asks: look around, or go there.
	std::string Follow(const Command &command, Engine &engine, PlayerInfo &player, Command &show,
		const Wording::Words &words);
	// Who gets the orders to the fleet, if that is another than before.
	std::string Ordered(const PlayerInfo &player, const Wording::Words &words);
	// What is chosen now and was not before.
	std::vector<std::string> Chosen(const Engine &engine, const PlayerInfo &player, const Wording::Words &words);


private:
	Lookout lookout;
	Outcome outcome;
	// The key that was pressed since the engine waited last, and where the ship was then and what it had chosen.
	Command pressed;
	const System *system = nullptr;
	std::vector<const void *> chosen;
	std::vector<std::string> ordered;
	// A ship is chosen no longer, and nothing in its place. That is said a frame later, for at boarding a screen opens.
	bool isLost = false;
};
