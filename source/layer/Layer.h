/* Layer.h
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
#include "Events.h"
#include "Voice.h"

#include "../SDL.h"



// The one object that holds the parts of the layer, each with its own state.
//
// The functions with which the game draws belong to no object and are given nothing to pass on. So they can only reach
// what belongs to nobody either: that is this object, and nothing else of ours.
class Layer {
public:
	// Where a key is pressed: in a field it is typed, in flight it may be held to steer.
	enum class Place {
		SCREEN,
		FIELD,
		FLIGHT
	};


public:
	static Layer &Get();
	// A key was pressed, or goes on being held. Whether it was for the layer: then the game does not get it.
	bool Press(SDL_Keycode key, bool isHeld, Place place);
	// To be called every frame, once the panels have been stepped.
	void Step(bool isPaused, bool isFastForward);


public:
	Capture capture;
	Events events;
	Voice voice;
};
