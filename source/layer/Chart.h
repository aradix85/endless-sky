/* Chart.h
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

#include "Coloring.h"
#include "Map.h"
#include "Read.h"
#include "Trail.h"
#include "Wording.h"

#include "../SDL.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class MapDetailPanel;
class Panel;
class System;



// The keys on the map of the game: they go through its places, and have the game do there what a click would.
class Chart {
public:
	// What a button of the map asks of us, or what the map has to tell.
	enum class Use {
		ORDER,
		MISSIONS,
		SEND,
		CALL_BACK,
		FOUND_NOTHING
	};


public:
	// The map opens, at this system if there is one: it was opened for that, or comes from another map. And it closes.
	void Open(MapDetailPanel &map, const System *at, const Wording::Words &words);
	void Close(const MapDetailPanel &map);
	bool IsOn(const Panel *panel) const;
	// The game has chosen another system by a key of its own, or changed the route: go on from there.
	void Follow(const Wording::Words &words);

	// The game gives this key to the map. What there is to say besides the place where the player then is; or nothing at
	// all if the key is not for us. The game writes on the map why no route goes to the chosen system, if that is so.
	std::optional<std::string> Press(SDL_Keycode key, Uint16 mod, const std::string &refusal,
		const Wording::Words &words);
	// A button was pressed; this is the name of the value that the player heard last. What there is to say besides.
	std::string Do(Use use, const std::string &value, const Wording::Words &words);
	// What there is to say of the place where the player is. The legend is that of how the map is coloured now.
	void Tell(Read &now, const std::string &legend, const Wording::Words &words) const;
	// The map is coloured by the value with this name, if it can be: that is the one that the player hears.
	void Color(const std::string &value);


private:
	Map Asked(const Wording::Words &words) const;
	bool Walk(SDL_Keycode key, Uint16 mod, const Wording::Words &words);
	// The picture of the map goes along with the player.
	void Look(const System *system);
	// The route goes to where the player is, or with Shift from its end on to there. Why not, if it does not.
	std::string Go(bool isAdded, const std::string &refusal, const Wording::Words &words);

	// The groups of the map, with the systems in the order that was asked for.
	std::vector<Trail::Group> Places(const Wording::Words &words) const;
	// Another order of the systems by this value: highest first, lowest first, and nearest first again.
	void Reorder(const std::string &value, const Wording::Words &words);
	// The route goes past all missions, each time to the nearest of what is left. Where it does not come.
	std::string PassAll(const Wording::Words &words);
	std::string Send(const Wording::Words &words);


private:
	MapDetailPanel *map = nullptr;
	Trail trail;
	std::unique_ptr<const Coloring> coloring;
	// By which value the systems stand, if not by their distance, and whether the highest comes first.
	std::string order;
	bool isHighest = false;
	// The route that the places were made with.
	std::vector<const System *> plan;
};
