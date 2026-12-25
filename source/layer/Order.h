/* Order.h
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

class Engine;
class PlayerInfo;



// Enter in flight: the ship of the player goes to a thing and does there what fits, by the commands and the orders of
// the game itself. No other ship gets the order. To be given only while the engine waits.
class Order {
public:
	// What there is to say of it, or why it cannot be done; nothing if the game says it itself.
	static std::string Give(const Thing &thing, Engine &engine, PlayerInfo &player, const Wording::Words &words);
	// Whether it is a ship to talk to: then that is chosen, and the rest is for the screen.
	static bool IsToHail(const Thing &thing, const PlayerInfo &player);
};
