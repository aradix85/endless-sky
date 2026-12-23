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

#include "../Command.h"
#include "../GameData.h"
#include "../Interface.h"
#include "Keys.h"
#include "../Message.h"
#include "../Panel.h"
#include "../Point.h"
#include "Read.h"
#include "../Screen.h"
#include "../UI.h"

#include <algorithm>
#include <cmath>
#include <map>

using namespace std;

namespace {
	// From data/_ui/layer.txt, or nothing. Until everything is loaded another thread is still reading it.
	const Message *Find(const string &name)
	{
		return GameData::IsLoaded() ? GameData::Messages().Find(name) : nullptr;
	}

	string Words(const string &name, const map<string, string> &places)
	{
		const Message *message = Find(name);
		return message ? message->Text(places) : string();
	}

	string NameOf(const Panel &panel)
	{
		return string("screen: ") + panel.AccessibilityId();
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
		const Point end(bar.place.x + value * bar.place.width, bar.place.y + (1. - value) * bar.place.height);
		const Point place = end - Screen::TopLeft();
		// The game takes the place of the mouse, and leaves out what is behind the comma once it knows the zoom.
		const auto Mouse = [](double at) {
			return static_cast<mouse_pos_t>(ceil(round(at) * Screen::Zoom() / 100.));
		};

		SDL_Event event{};
		event.type = SDL_MOUSEBUTTONDOWN;
		event.button.button = SDL_BUTTON_LEFT;
		event.button.clicks = 1;
		event.button.x = Mouse(place.X());
		event.button.y = Mouse(place.Y());
		ui.Handle(event);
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



bool Layer::Press(SDL_Keycode key, bool isHeld, Place place, const Panel *panel, UI &ui)
{
	const Picture *picture = place == Place::SCREEN && panel && Reads(*panel) ? capture.Of(panel) : nullptr;
	const Command command = place == Place::FIELD ? Command() : Keys::Ours(key);
	const bool isOfScreen = !command.Has(Command::READ_BACK) && !command.Has(Command::READ_FORWARD);
	if(!command || (isOfScreen && !picture))
	{
		// Steering may not silence every warning.
		if(!Keys::IsAside(key) && (!isHeld || place != Place::FLIGHT))
			voice.Stop();
		const bool isOurs = picture && Walk(key, panel, ui);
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
	else if(!isHeld || !command.Has(Command::WHERE))
	{
		voice.Stop();
		const Read now(*picture, Words);
		Reader &reader = readers[screen];
		Say(command.Has(Command::WHERE) ? reader.Where(now) : reader.Value(now, command.Has(Command::NEXT_VALUE)));
	}
	return true;
}



bool Layer::Walk(SDL_Keycode key, const Panel *panel, UI &ui)
{
	const Picture *picture = capture.Of(panel);
	const Keys::Way way = Keys::WayOf(key);
	if(!picture || way == Keys::Way::NONE)
		return false;
	const Read now(*picture, Words);
	if(!now.row.empty())
		return false;

	Reader &reader = readers[screen];
	const Read::Thing *thing = reader.At(now);
	if(way == Keys::Way::UP || way == Keys::Way::DOWN)
		Say(reader.Go(now, way == Keys::Way::DOWN));
	else if(thing && way == Keys::Way::ENTER && thing->key)
		Type(ui, thing->key);
	else if(thing && way != Keys::Way::ENTER && !now.bars.empty())
		Fill(ui, *thing, way == Keys::Way::RIGHT);
	else
		return false;
	return true;
}



void Layer::Step(const shared_ptr<const Panel> &panel, bool isWaiting, bool isPaused, bool isFastForward)
{
	for(const string &text : events.Step(isPaused, isFastForward))
		Say(text);

	const bool isRead = panel && Reads(*panel);
	if(panel != screen.lock())
	{
		screen = panel;
		erase_if(readers, [](const auto &it) { return it.first.expired(); });
		readers[screen].Open(isRead ? Words(NameOf(*panel), {}) : string());
	}
	if(const Picture *picture = isRead ? capture.Of(panel.get()) : nullptr)
	{
		Read now(*picture, Words);
		if(isWaiting)
			now.row = Words("layer: waiting", {{"<row>", now.row}});
		Say(readers[screen].Step(now));
	}
	voice.Step();
}



void Layer::Return()
{
	screen.reset();
}



void Layer::Say(const string &text)
{
	voice.Say(Read::Named(text, Words));
}
