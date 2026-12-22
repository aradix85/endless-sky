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

#include "../accessibility/AccessCapture.h"
#include "../accessibility/AccessInspector.h"
#include "../AsteroidField.h"
#include "../DataWriter.h"
#include "../Engine.h"
#include "../Flotsam.h"
#include "../Government.h"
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
#include <set>

using namespace std;

namespace {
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
	for(const shared_ptr<Panel> &panel : ui.Stack())
	{
		out.Write("panel", panel->AccessibilityId());
		out.BeginChild();
		for(const AccessCapture::Item &item : AccessCapture::Raw(panel.get()))
			out.Write("text", Token(item.text), item.x, item.y, item.brightness);
		for(const AccessCapture::Item &item : AccessCapture::Buttons(panel.get()))
			out.Write("button", Token(item.text), Token(string(1, item.key)), item.isActive ? 1 : 0);
		for(const auto &[name, value] : AccessCapture::Bars(panel.get()))
			out.Write("bar", name, value);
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
