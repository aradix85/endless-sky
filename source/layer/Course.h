/* Course.h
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

#include "Map.h"
#include "Picture.h"
#include "Read.h"
#include "Trail.h"
#include "Wording.h"

#include "../SDL.h"

#include <string>

class MapPanel;
class System;



// Takes the player through the places on a map of the game: its picture goes along, and the ship is sent there. This is
// the same on every map.
class Course {
public:
	void Open(MapPanel &map);
	// The places of this map, as the player may know them.
	Map Asked(const Wording::Words &words) const;
	// Whether this key goes through the places. Then the picture went along.
	bool Walk(SDL_Keycode key, Uint16 mod, const Wording::Words &words);
	void Look(const System *system) const;
	// The route goes to where the player is, or with Shift from its end on to there. Why not, if it does not: the game
	// writes on the map why no route goes to the system that is chosen there, if that is so.
	std::string Go(bool isAdded, const std::string &refusal, const Wording::Words &words);

	// What there is to say of the place where the player is; of what the map draws only the buttons.
	Read Tell(const Picture &picture, const Wording::Words &words) const;
	// The same for every place: where the player is, and the route.
	void AddRoute(Read &now, const Wording::Words &words) const;
	// The colours of the map in words, as the game draws them beside it.
	static std::string Legend(const Picture &picture, const Wording::Words &words);


public:
	MapPanel *map = nullptr;
	Trail trail;
};
