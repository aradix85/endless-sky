/* Questions.cpp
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

#include "Questions.h"

#include "../accessibility/AccessInspector.h"
#include "../AsteroidField.h"
#include "../DataWriter.h"
#include "../Engine.h"
#include "../Flotsam.h"
#include "../Government.h"
#include "../layer/Layer.h"
#include "../Minable.h"
#include "../Outfit.h"
#include "../Panel.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Preferences.h"
#include "../ScanType.h"
#include "../Screen.h"
#include "../Ship.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../UI.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <set>

using namespace std;

namespace {
	// What has a list behind it only if the game tells one.
	void Line(DataWriter &out, const string &kind, const string &name, const vector<double> &values,
		const vector<string> &names, const optional<string> &list, bool isChosen = false)
	{
		out.WriteToken(kind);
		out.WriteToken(Questions::Token(name));
		for(const double value : values)
			out.WriteToken(value);
		for(const string &it : names)
			out.WriteToken(it);
		if(list)
			out.WriteToken(*list);
		if(isChosen)
			out.WriteToken("chosen");
		out.Write();
	}

	void Drawn(DataWriter &out, const Picture &picture)
	{
		for(const Picture::Text &it : picture.texts)
			Line(out, "text", it.text, {it.x, it.y, it.brightness, it.isInSight ? 1. : 0., it.isPlaced ? 1. : 0.},
				{it.color.value_or(string()), to_string(it.section)}, it.list, it.isChosen);
		for(const Picture::Area &it : picture.areas)
			out.Write("area", it.x, it.y, it.width, it.height, it.color);
		for(const Picture::Button &it : picture.buttons)
			out.Write("button", Questions::Token(it.label), Questions::Token(string(1, it.key)), it.isActive ? 1 : 0,
				it.x, it.y, it.width, it.height, it.isChosen ? 1 : 0);
		for(const Picture::List &it : picture.lists)
			out.Write("list", it.name, it.x, it.y, it.width, it.height, it.isChosen ? 1 : 0, it.count.number,
				it.count.rows, it.count.chosen);
		for(const Picture::Sprite &it : picture.sprites)
			Line(out, "sprite", it.name, {it.x, it.y, it.width, it.height, static_cast<double>(it.number)}, {}, it.list);
		for(const Picture::Sprite &it : picture.outlines)
			out.Write("outline", it.name, it.x, it.y, it.width, it.height);
		for(const Picture::Bar &it : picture.bars)
			out.Write("bar", it.name, it.value, it.x, it.y, it.width, it.height);
	}

	// Start a node for something in space; its properties follow as children.
	void Begin(DataWriter &out, const string &kind, const string &name, const Point &position)
	{
		out.Write(kind, Questions::Token(name), position.X(), position.Y());
		out.BeginChild();
	}

	string Noun(const StellarObject &object)
	{
		if(object.HasValidPlanet())
			return object.GetPlanet()->Noun();
		return object.IsStar() ? "star" : object.IsStation() ? "station" : object.IsMoon() ? "moon" : "planet";
	}

	void Objects(DataWriter &out, const Ship &flagship, const System &here)
	{
		for(const StellarObject &object : here.Objects())
		{
			if(!object.HasSprite())
				continue;
			const Planet *planet = object.HasValidPlanet() ? object.GetPlanet() : nullptr;
			Begin(out, "object", object.DisplayName(), object.Position());
			out.Write("noun", Noun(object));
			out.Write("radius", object.Radius());
			Questions::Flag(out, planet && planet->IsAccessible(&flagship), "accessible");
			Questions::Flag(out, planet && planet->CanLand(flagship), "may land");
			Questions::Flag(out, flagship.GetTargetStellar() == &object, "target");
			out.EndChild();
		}
	}

	void Ships(DataWriter &out, const Ship &flagship, const System &here, const Engine &engine)
	{
		for(const shared_ptr<Ship> &ship : AccessInspector::Ships(engine))
		{
			if(ship.get() == &flagship || ship->GetSystem() != &here || ship->IsDestroyed())
				continue;
			Begin(out, "ship", ship->GivenName(), ship->Position());
			out.Write("model", ship->DisplayModelName());
			out.Write("government", ship->GetGovernment()->DisplayName());
			Questions::Flag(out, ship->IsYours(), "yours");
			Questions::Flag(out, ship->GetGovernment()->IsEnemy(), "enemy");
			Questions::Flag(out, ship->IsDisabled(), "disabled");
			Questions::Flag(out, ship->IsCloaked(), "cloaked");
			Questions::Flag(out, ship->GetTargetShip().get() == &flagship, "targets you");
			Questions::Flag(out, flagship.GetTargetShip() == ship, "target");
			out.EndChild();
		}
	}

	void Asteroids(DataWriter &out, const PlayerInfo &player, const Engine &engine)
	{
		for(const shared_ptr<Minable> &minable : AccessInspector::Asteroids(engine).Minables())
		{
			Begin(out, "asteroid", minable->DisplayName(), minable->Position());
			Questions::Flag(out, player.CanScan(minable) & ScanType::ASTEROID, "scanned");
			Questions::Flag(out, player.Flagship()->GetTargetAsteroid() == minable, "target");
			out.EndChild();
		}
	}

	void Adrift(DataWriter &out, const Engine &engine)
	{
		for(const shared_ptr<Flotsam> &flotsam : AccessInspector::FlotsamList(engine))
		{
			Begin(out, "flotsam", flotsam->OutfitType() ? flotsam->OutfitType()->DisplayName()
				: flotsam->CommodityType(), flotsam->Position());
			out.Write("count", flotsam->Count());
			out.EndChild();
		}
	}

	// An exit has no place in the system, only a direction on the map.
	void Exits(DataWriter &out, const PlayerInfo &player, const System &here)
	{
		const Ship &flagship = *player.Flagship();
		const ShipJumpNavigation &navigation = flagship.JumpNavigation();
		const set<const System *> &exits = navigation.HasJumpDrive()
			? here.JumpNeighbors(navigation.JumpRange()) : here.Links();
		for(const System *system : exits)
		{
			Begin(out, "exit", system->TrueName(), system->Position() - here.Position());
			Questions::Flag(out, player.HasSeen(*system), "seen");
			Questions::Flag(out, player.KnowsName(*system), "name known");
			Questions::Flag(out, flagship.GetTargetSystem() == system, "target");
			out.EndChild();
		}
	}
}



string Questions::Token(string text)
{
	ranges::replace_if(text, [](unsigned char c) { return c < ' '; }, ' ');
	ranges::replace(text, '`', '\'');
	return text;
}



void Questions::Flag(DataWriter &out, bool isSet, const string &name)
{
	if(isSet)
		out.Write(name);
}



string Questions::Screen(const UI &ui)
{
	DataWriter out;
	const Capture &capture = Layer::Get().capture;
	const vector<const Picture *> under = ui.Stack().empty() ? vector<const Picture *>()
		: capture.Under(ui.Stack().back().get());
	for(const shared_ptr<Panel> &panel : ui.Stack())
	{
		const Picture *picture = capture.Of(panel.get());
		if(ranges::count(under, picture))
			out.Write("panel", panel->AccessibilityId(), "under");
		else
			out.Write("panel", panel->AccessibilityId());
		out.BeginChild();
		if(picture)
			Drawn(out, *picture);
		out.EndChild();
	}
	return out.SaveToString();
}



string Questions::Near(const PlayerInfo &player, const Engine &engine)
{
	DataWriter out;
	const Ship *flagship = player.Flagship();
	const System *here = player.GetSystem();
	if(!flagship || !here)
		return out.SaveToString();

	const double zoom = Preferences::ViewZoom();
	out.Write("view", Screen::Width() / zoom, Screen::Height() / zoom);
	Flag(out, engine.IsPaused(), "paused");
	Begin(out, "self", flagship->GivenName(), flagship->Position());
	out.Write("facing", flagship->Facing().AbsDegrees());
	out.Write("velocity", flagship->Velocity().X(), flagship->Velocity().Y());
	out.EndChild();

	Objects(out, *flagship, *here);
	Ships(out, *flagship, *here, engine);
	Asteroids(out, player, engine);
	Adrift(out, engine);
	Exits(out, player, *here);
	return out.SaveToString();
}
