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
#include "../Command.h"
#include "Events.h"
#include "Lookout.h"
#include "Pointer.h"
#include "Reader.h"
#include "Thing.h"
#include "Voice.h"

#include "../SDL.h"

#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <vector>

class Engine;
class Panel;
class PlayerInfo;
class System;
class UI;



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
	// Whether the layer reads this screen. The old layer reads the others.
	static bool Reads(const Panel &panel);
	// From data/_ui/layer.txt, with these places filled in; nothing if it has no such words.
	static std::string Words(const std::string &name, std::map<std::string, std::string> places);

	// Whether this is the real mouse moving over a screen that the layer reads, and not dragging. The game does not get
	// that, for there it would light up another row, or have a key work on it.
	static bool IsMouse(const SDL_Event &event, const Panel *panel);

	// A key was pressed on this screen, or goes on being held; what it does in a list of ours is done to all panels.
	// Whether it was for the layer: then the game does not get it.
	bool Press(SDL_Keycode key, Uint16 mod, bool isHeld, Place place, const Panel *panel, UI &ui);
	// The game got this key on this screen: say what comes of it, or that nothing does. But one that only moves is silent
	// where it can go no further.
	void Passed(SDL_Keycode key, Uint16 mod, const Panel *panel);
	// To be called every frame, once the panels have been stepped. The screen is the one that gets the keys, and it may be
	// waiting for a key that it takes over.
	void Step(const std::shared_ptr<const Panel> &panel, const PlayerInfo &player, bool isWaiting, bool isPaused,
		bool isFastForward);
	// To be called every frame while the engine waits, also when another screen lies over space.
	void Fly(Engine &engine, PlayerInfo &player, UI &ui, bool isOnTop);
	// The player was in another program: say the screen as if it opened.
	void Return();

	// Say this once it is its turn. It may be called on any thread.
	void Say(const std::string &text);


private:
	// A key to look around, for what is there can only be read once the engine waits.
	void Look(const Command &command, bool isHeld);
	// A key on a screen where the game has no list: it goes through the bars or the buttons, and uses them. In a dialog
	// and where something is typed the arrows up and down go through the values.
	bool Walk(SDL_Keycode key, Uint16 mod, const Panel *panel, UI &ui);
	// Do in flight what this command of ours asks: look around, or go there.
	void Follow(const Command &command, const std::vector<Thing> &things, Engine &engine, PlayerInfo &player, UI &ui);
	// Say what this command of ours asks of the screen.
	void Answer(const Command &command, const Read &now, const Panel &panel, UI &ui);


public:
	Capture capture;
	Events events;
	Lookout lookout;
	Pointer pointer;
	Voice voice;
	// Each keeps the place of the player on its screen, for the time that another one lies over it.
	std::map<std::weak_ptr<const Panel>, Reader, std::owner_less<>> readers;
	std::weak_ptr<const Panel> screen;
	// Where the key went down that is held now. On another screen it does nothing: what it opened, it would also use. So
	// it is with Enter everywhere, for a conversation goes on to the next question on the same screen; and with Space, but
	// where it is typed or fires.
	const Panel *pressedOn = nullptr;
	// The key to look around that was pressed since the engine waited last, and where the ship was then and what it had
	// chosen.
	Command look;
	const System *system = nullptr;
	std::vector<const void *> chosen;
	// Whether something was said since the game got a key.
	std::atomic<bool> isAnswered = false;
};
