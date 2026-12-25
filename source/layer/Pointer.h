/* Pointer.h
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

#include "Capture.h"
#include "Picture.h"
#include "../Point.h"

#include "../SDL.h"

#include <optional>
#include <string>

class Panel;
class UI;



// Does with the mouse of the game what only the mouse can do. The real one stays where it is. And it types a key, for
// what the game has only a key for.
class Pointer {
public:
	// Where it stands in place of the real one, or nothing.
	const std::optional<Point> &At() const;
	// Whether it is meant for something that other things may lie over.
	bool IsBehind() const;
	// What the game explains of the thing in this place, or nothing. For this the screen is drawn with the pointer
	// there, and then again without it, so that nothing stays lit up.
	std::string Explain(const Picture::Place &place, bool isBehind, const Panel &panel, const Capture &capture, UI &ui);
	static void Click(const Point &point, UI &ui);
	static void Type(SDL_Keycode key, UI &ui);


private:
	void Move(const Point &point, UI &ui);


private:
	std::optional<Point> at;
	bool isBehind = false;
};
