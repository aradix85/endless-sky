/* Bridge.h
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

class PlayerInfo;
class UI;



// A workbench: lets a program on this machine question and operate the running
// game. It stays shut unless the environment variable ES_BRIDGE names a port.
//
// The first line of a request says what is wanted:
//   alive              what is loaded
//   screen             every panel, with all text, buttons and bars drawn on it
//   near               everything in the system the player is in
//   world              every system, planet and mission in the game
//   value <condition>  one of the game's own conditions
//   do                 the lines after it are a test, in the language of the
//                      game's integration tests; the answer comes at its end
//   quit               close the game, as closing its window does
// The first word of the answer is "ok", "error", "refused" or "unknown".
class Bridge {
public:
	// Handle what was asked. To be called every frame, on the main thread, once
	// the panels have been stepped.
	static void Step(PlayerInfo &player, UI &menuPanels, UI &gamePanels);
};
