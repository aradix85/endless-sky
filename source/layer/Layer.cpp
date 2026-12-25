/* Layer.cpp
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

#include "Layer.h"

#include "Around.h"
#include "../GameData.h"
#include "../Interface.h"
#include "Keys.h"
#include "../Message.h"
#include "Order.h"
#include "../Panel.h"
#include "Picture.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "Read.h"
#include "../Ship.h"
#include "../image/Sprite.h"
#include "../UI.h"
#include "Wording.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <utility>

using namespace std;

namespace {
	// From data/_ui/layer.txt, or nothing. Until everything is loaded another thread is still reading it.
	const Message *Find(const string &name)
	{
		return GameData::IsLoaded() ? GameData::Messages().Find(name) : nullptr;
	}

	// The model of a ship, by the name of its picture.
	string ModelOf(const string &picture)
	{
		for(const auto &[name, ship] : GameData::Ships())
			if(ship.GetSprite() && ship.GetSprite()->Name() == picture)
				return ship.DisplayModelName();
		return {};
	}

	string NameOf(const Panel &panel)
	{
		return string("screen: ") + panel.AccessibilityId();
	}

	// What stands on this screen, or nothing if it was not drawn.
	optional<Read> Now(const Capture &capture, const Panel *panel)
	{
		const Picture *picture = capture.Of(panel);
		return picture ? optional<Read>(in_place, *picture, Layer::Words, capture.Under(panel)) : nullopt;
	}

	void Type(UI &ui, SDL_Keycode key)
	{
		SDL_Event event{};
		event.type = SDL_KEYDOWN;
#ifdef ES_USE_SDL3
		event.key.key = key;
#else
		event.key.keysym.sym = key;
#endif
		ui.Handle(event);
	}

	// Fill a bar one step more or less, by a click where it then ends. A lying bar fills from the left, a standing one
	// from below.
	void Fill(UI &ui, const Read::Thing &bar, bool isMore)
	{
		const double step = GameData::Interfaces().Get("layer")->GetValue("bar step");
		const double value = clamp((round(bar.value / step) + (isMore ? 1. : -1.)) * step, 0., 1.);
		Pointer::Click(Point(bar.place.x + value * bar.place.width, bar.place.y + (1. - value) * bar.place.height), ui);
	}
}



Layer &Layer::Get()
{
	static Layer layer;
	return layer;
}



bool Layer::Reads(const Panel &panel)
{
	return Find(NameOf(panel));
}



string Layer::Words(const string &name, map<string, string> places)
{
	if(const auto it = places.find("<shown>"); it != places.end())
	{
		it->second = ModelOf(it->second);
		if(it->second.empty())
			return {};
	}
	const Message *message = Find(name);
	return message ? message->Text(places) : string();
}



bool Layer::IsMouse(const SDL_Event &event, const Panel *panel)
{
	return event.type == SDL_MOUSEMOTION && !(event.motion.state & SDL_BUTTON(1)) && panel && Reads(*panel);
}



bool Layer::Press(SDL_Keycode key, Uint16 mod, bool isHeld, Place place, const Panel *panel, UI &ui)
{
	const bool isUse = place == Place::SCREEN ? Keys::IsUse(key, mod) : Keys::WayOf(key, mod) == Keys::Way::ENTER;
	if(isHeld && (panel != pressedOn || isUse))
		return true;
	pressedOn = panel;
	const optional<Read> now = place != Place::FLIGHT && panel && Reads(*panel) ? Now(capture, panel) : nullopt;
	const Command command = place == Place::FIELD ? Command() : Keys::Ours(key, mod, place == Place::FLIGHT);
	if(Keys::IsLook(command))
	{
		Look(command, isHeld);
		return true;
	}
	const bool isOfScreen = !command.Has(Command::READ_BACK | Command::READ_FORWARD);
	if(!command || (isOfScreen && !now))
	{
		// Steering may not silence every warning.
		if(!Keys::IsAside(key) && (!isHeld || place != Place::FLIGHT))
			voice.Stop();
		const bool isOurs = now && Walk(key, mod, panel, ui);
		if(isOurs && !isHeld)
			voice.Key(SDL_GetKeyName(key));
		return isOurs;
	}

	if(!isHeld)
		voice.Key(command.Description());
	if(command.Has(Command::READ_BACK))
		voice.Back();
	else if(command.Has(Command::READ_FORWARD))
		voice.Forward();
	else if(now && (!isHeld || !command.Has(Command::WHERE | Command::EXPLAIN)))
	{
		voice.Stop();
		Answer(command, *now, *panel, ui);
	}
	return true;
}



void Layer::Look(const Command &command, bool isHeld)
{
	// Enter works once, however long it is held.
	if(isHeld && command.Has(Command::GO_THERE))
		return;
	if(!isHeld)
		voice.Key(command.Description());
	voice.Stop();
	look = command;
}



bool Layer::Walk(SDL_Keycode key, Uint16 mod, const Panel *panel, UI &ui)
{
	const Keys::Way way = Keys::WayOf(key, mod);
	const optional<Read> now = way == Keys::Way::NONE ? nullopt : Now(capture, panel);
	if(!now || now->isList)
		return false;

	Reader &reader = readers[screen];
	const Read::Thing *thing = reader.At(*now);
	const bool isForward = way == Keys::Way::DOWN;
	if(isForward || way == Keys::Way::UP)
		Say(now->Things().empty() ? reader.Value(*now, isForward) : reader.Go(*now, isForward));
	else if(thing && way == Keys::Way::ENTER && thing->key)
	{
		Passed(thing->key, KMOD_NONE, panel);
		Type(ui, thing->key);
	}
	else if(thing && way != Keys::Way::ENTER && !now->bars.empty())
		Fill(ui, *thing, way == Keys::Way::RIGHT);
	else
		return false;
	return true;
}



void Layer::Passed(SDL_Keycode key, Uint16 mod, const Panel *panel)
{
	const optional<Read> now = Reads(*panel) ? Now(capture, panel) : nullopt;
	if(!now || Keys::IsAside(key))
		return;
	isAnswered = false;
	if(Keys::IsMovement(key))
	{
		readers[screen].Move(Keys::WayOf(key, KMOD_NONE) != Keys::Way::NONE);
		return;
	}
	const string nothing = Keys::IsOfGame(key, mod) ? string() : Words("layer: nothing", {});
	// In a dialog this is for the button that is chosen.
	if(Keys::IsUse(key, mod) && !now->button.empty())
	{
		readers[screen].Ask(now->button);
		return;
	}
	// Shift is only for a button that wants it.
	auto it = ranges::find(now->buttons, Keys::Typed(key, mod), &Read::Thing::key);
	if(it == now->buttons.end())
		it = ranges::find(now->buttons, key, &Read::Thing::key);
	readers[screen].Ask(it == now->buttons.end() || it->isActive ? nothing : it->text);
}



void Layer::Step(const shared_ptr<const Panel> &panel, const PlayerInfo &player, bool isWaiting, bool isPaused,
	bool isFastForward)
{
	for(const string &text : events.Step(isPaused, isFastForward))
		Say(text);

	const bool isRead = panel && Reads(*panel);
	if(panel != screen.lock())
	{
		screen = panel;
		erase_if(readers, [](const auto &it) { return it.first.expired(); });
		// A planet is called by its name.
		map<string, string> places;
		if(player.GetPlanet())
			player.AddPlayerSubstitutions(places);
		readers[screen].Open(isRead ? Words(NameOf(*panel), places) : string());
	}
	if(optional<Read> now = isRead ? Now(capture, panel.get()) : nullopt)
	{
		if(isWaiting)
			now->AddToRow(Words("layer: waiting", {}));
		Say(readers[screen].Step(*now, isAnswered));
	}
	voice.Step();
}



void Layer::Fly(Engine &engine, PlayerInfo &player, UI &ui, bool isOnTop)
{
	const Command command = exchange(look, Command());
	const Ship *flagship = player.Flagship();
	if(!isOnTop || !flagship || player.GetPlanet())
	{
		lookout.Open();
		return;
	}
	const vector<const void *> before = exchange(chosen, Around::Chosen(player));
	// What is chosen on arrival the hint tells.
	const bool isElsewhere = exchange(system, player.GetSystem()) != player.GetSystem();
	if(isElsewhere)
		lookout.Open();
	const bool isChosen = !isElsewhere && chosen != before;
	if(!command && !isChosen)
		return;

	const vector<Thing> things = Around::Look(engine, player, Words);
	if(command)
		Follow(command, things, engine, player, ui);
	if(!isChosen)
		return;
	string text;
	for(size_t i = 0; i < before.size(); ++i)
		if(chosen[i] && chosen[i] != before[i])
			Say(text = lookout.Follow(things, chosen[i], Words));
	// A ship that is chosen no longer, and nothing in its place.
	if(text.empty() && !chosen.front() && before.front())
		Say(Words("layer: no target", {}));
}



void Layer::Follow(const Command &command, const vector<Thing> &things, Engine &engine, PlayerInfo &player, UI &ui)
{
	const Thing *thing = lookout.At(things);
	if(command.Has(Command::NEXT_KIND | Command::PREVIOUS_KIND))
		Say(lookout.Turn(things, command.Has(Command::NEXT_KIND), Words));
	// Enter works on what was said last, so first there has to be something.
	else if(!command.Has(Command::GO_THERE) || !thing)
		Say(lookout.Go(things, !command.Has(Command::PREVIOUS_THING), Words));
	else
	{
		Say(Order::Give(*thing, engine, player, Words));
		if(Order::IsToHail(*thing, player))
			Type(ui, SDL_GetKeyFromName(Command::HAIL.KeyName().c_str()));
		// She knows what was chosen for it.
		chosen = Around::Chosen(player);
	}
}



void Layer::Return()
{
	screen.reset();
}



void Layer::Say(const string &text)
{
	if(!text.empty())
		isAnswered = true;
	for(const string &paragraph : Wording::Paragraphs(text))
		voice.Say(Wording::Named(paragraph, Words));
}



void Layer::Answer(const Command &command, const Read &now, const Panel &panel, UI &ui)
{
	Reader &reader = readers[screen];
	if(command.Has(Command::WHERE))
		Say(reader.Where(now));
	else if(command.Has(Command::PREVIOUS_VALUE | Command::NEXT_VALUE))
		Say(reader.Value(now, command.Has(Command::NEXT_VALUE)));
	else if(const Picture::Place *spot = reader.Place(now))
		Say(Wording::Plain(pointer.Explain(*spot, reader.IsBehind(), panel, capture, ui)));
}
