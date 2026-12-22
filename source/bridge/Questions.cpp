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
	// A token of a data file cannot hold a line break, nor both kinds of quotes.
	string Token(string text)
	{
		ranges::replace_if(text, [](unsigned char c) { return c < ' '; }, ' ');
		ranges::replace(text, '`', '\'');
		return text;
	}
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



namespace {
	// Start a node for something in space; its properties follow as children.
	void Begin(DataWriter &out, const string &kind, const string &name, const Point &position)
	{
		out.Write(kind, Token(name), position.X(), position.Y());
		out.BeginChild();
	}

	void Flag(DataWriter &out, bool isSet, const string &name)
	{
		if(isSet)
			out.Write(name);
	}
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

	for(const StellarObject &object : here->Objects())
		if(object.HasSprite())
		{
			const bool isPlanet = object.HasValidPlanet();
			Begin(out, "object", object.DisplayName(), object.Position());
			out.Write("noun", isPlanet ? object.GetPlanet()->Noun() : object.IsStar() ? "star"
				: object.IsStation() ? "station" : object.IsMoon() ? "moon" : "planet");
			out.Write("radius", object.Radius());
			Flag(out, isPlanet && object.GetPlanet()->IsAccessible(flagship), "accessible");
			Flag(out, isPlanet && object.GetPlanet()->CanLand(*flagship), "may land");
			Flag(out, flagship->GetTargetStellar() == &object, "target");
			out.EndChild();
		}

	for(const shared_ptr<Ship> &ship : AccessInspector::Ships(engine))
		if(ship.get() != flagship && ship->GetSystem() == here && !ship->IsDestroyed())
		{
			Begin(out, "ship", ship->GivenName(), ship->Position());
			out.Write("model", ship->DisplayModelName());
			out.Write("government", ship->GetGovernment()->DisplayName());
			Flag(out, ship->IsYours(), "yours");
			Flag(out, ship->GetGovernment()->IsEnemy(), "enemy");
			Flag(out, ship->IsDisabled(), "disabled");
			Flag(out, ship->IsCloaked(), "cloaked");
			Flag(out, ship->GetTargetShip().get() == flagship, "targets you");
			Flag(out, flagship->GetTargetShip() == ship, "target");
			out.EndChild();
		}

	for(const shared_ptr<Minable> &minable : AccessInspector::Asteroids(engine).Minables())
	{
		Begin(out, "asteroid", minable->DisplayName(), minable->Position());
		Flag(out, player.CanScan(minable) & ScanType::ASTEROID, "scanned");
		Flag(out, flagship->GetTargetAsteroid() == minable, "target");
		out.EndChild();
	}

	for(const shared_ptr<Flotsam> &flotsam : AccessInspector::FlotsamList(engine))
	{
		Begin(out, "flotsam", flotsam->OutfitType() ? flotsam->OutfitType()->DisplayName()
			: flotsam->CommodityType(), flotsam->Position());
		out.Write("count", flotsam->Count());
		out.EndChild();
	}

	// An exit has no place in the system, only a direction on the map.
	const ShipJumpNavigation &navigation = flagship->JumpNavigation();
	const set<const System *> &exits = navigation.HasJumpDrive()
		? here->JumpNeighbors(navigation.JumpRange()) : here->Links();
	for(const System *system : exits)
	{
		Begin(out, "exit", system->TrueName(), system->Position() - here->Position());
		Flag(out, player.HasSeen(*system), "seen");
		Flag(out, player.KnowsName(*system), "name known");
		Flag(out, flagship->GetTargetSystem() == system, "target");
		out.EndChild();
	}
	return out.SaveToString();
}
