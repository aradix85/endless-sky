/* Around.cpp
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

#include "Around.h"

#include "../Engine.h"
#include "../Flotsam.h"
#include "../Government.h"
#include "../Minable.h"
#include "../Outfit.h"
#include "../Personality.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Preferences.h"
#include "../ScanType.h"
#include "../Screen.h"
#include "../Ship.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Wormhole.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using namespace std;

namespace {
	// Whether some of it stands on the picture, with the ship in the middle.
	bool IsInSight(const Body &body, const Ship &flagship)
	{
		const Point place = body.Position() - flagship.Position();
		const Point half = Screen::Dimensions() / (2. * Preferences::ViewZoom());
		return abs(place.X()) - body.Radius() < half.X() && abs(place.Y()) - body.Radius() < half.Y();
	}

	// Its text consists of these parts. What the player has chosen says so.
	Thing Make(const Body &body, double radius, Thing::Kind kind, vector<string> parts, const PlayerInfo &player,
		const Wording::Words &words)
	{
		const vector<const void *> chosen = Around::Chosen(player);
		if(ranges::find(chosen, &body) != chosen.end())
			parts.push_back(words("layer: target", {}));
		const Point place = body.Position() - player.Flagship()->Position();
		return {&body, kind, Wording::Together(parts), place.X(), place.Y(), radius};
	}

	// Where a wormhole leads, once the player has been through it.
	string Destination(const Planet &planet, const PlayerInfo &player, const Wording::Words &words)
	{
		const Wormhole &wormhole = *planet.GetWormhole();
		const System &system = wormhole.WormholeDestination(*player.GetSystem());
		if(!player.HasVisited(planet) || !wormhole.IsMappable() || !player.CanView(system))
			return {};
		return words("layer: leads to", {{"<system>", system.DisplayName()}});
	}

	// The star and the planets. Only where the player can land there is a name.
	Thing Stellar(const StellarObject &object, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		if(!object.HasValidPlanet() || !object.GetPlanet()->IsAccessible(&flagship))
			return Make(object, object.Radius(), Thing::Kind::BODY, {words(object.IsStar() ? "layer: star" : object.IsStation()
				? "layer: station" : object.IsMoon() ? "layer: moon" : "layer: planet", {})}, player, words);
		const Planet &planet = *object.GetPlanet();
		if(planet.IsWormhole())
			return Make(object, object.Radius(), Thing::Kind::EXIT, {planet.DisplayName(), planet.Noun(),
				Destination(planet, player, words)}, player, words);
		return Make(object, object.Radius(), Thing::Kind::PLANET, {planet.DisplayName(), planet.Noun(),
			planet.CanLand(flagship) ? string() : words("layer: refused", {})}, player, words);
	}

	// By the colours of the radar.
	Thing::Kind KindOf(const Ship &ship)
	{
		if(ship.IsYours() || (ship.GetPersonality().IsEscort() && !ship.GetGovernment()->IsEnemy()))
			return Thing::Kind::OWN;
		if(ship.IsDisabled())
			return Thing::Kind::WRECK;
		return ship.GetGovernment()->IsEnemy() ? Thing::Kind::ENEMY : Thing::Kind::OTHER;
	}

	Thing Vessel(const Ship &ship, const PlayerInfo &player, const Wording::Words &words)
	{
		const Thing::Kind kind = KindOf(ship);
		vector<string> parts = {ship.GivenName(), ship.DisplayModelName()};
		if(!ship.IsYours())
			parts.push_back(ship.GetGovernment()->DisplayName());
		if(ship.GetPersonality().IsTarget())
			parts.push_back(words("layer: wanted", {}));
		const shared_ptr<const Ship> target = ship.GetTargetShip();
		if(kind == Thing::Kind::ENEMY && target && target->IsYours())
			parts.push_back(words("layer: attacks", {}));
		if(kind == Thing::Kind::OWN && ship.IsDisabled())
			parts.push_back(words("layer: disabled", {}));
		return Make(ship, ship.Radius(), kind, parts, player, words);
	}

	void AddExits(vector<Thing> &things, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const System &here = *player.GetSystem();
		const ShipJumpNavigation &navigation = flagship.JumpNavigation();
		for(const System *system : navigation.HasJumpDrive() ? here.JumpNeighbors(navigation.JumpRange()) : here.Links())
			if(player.HasSeen(*system))
			{
				const bool isNext = Around::Chosen(player).back() == system;
				const string text = Wording::Together({player.KnowsName(*system) ? system->DisplayName()
					: words("layer: unknown system", {}), isNext ? words("layer: next jump", {}) : string()});
				const Point place = system->Position() - here.Position();
				things.push_back({system, Thing::Kind::EXIT, text, place.X(), place.Y(), 0., false});
			}
	}
}



vector<Thing> Around::Look(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	const Ship &flagship = *player.Flagship();
	vector<Thing> things;
	for(const StellarObject &object : player.GetSystem()->Objects())
		if(object.HasSprite() && object.IsVisible(flagship.Position()))
			things.push_back(Stellar(object, player, words));
	AddExits(things, player, words);
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(ship.get() != &flagship && ship->GetSystem() == player.GetSystem() && (ship->IsTargetable() || ship->IsYours())
				&& !ship->IsDestroyed())
			things.push_back(Vessel(*ship, player, words));
	// What an asteroid is only the scanner tells, and of what drifts around only that with a picture of its own.
	for(const shared_ptr<Minable> &minable : engine.Minables())
	{
		const bool isScanned = player.CanScan(minable) & ScanType::ASTEROID;
		if(isScanned || IsInSight(*minable, flagship))
			things.push_back(Make(*minable, minable->Radius(), Thing::Kind::ASTEROID, {isScanned
				? minable->DisplayName() + ' ' + minable->Noun() : words("layer: asteroid", {})}, player, words));
	}
	for(const shared_ptr<Flotsam> &box : engine.Boxes())
		if(IsInSight(*box, flagship))
			things.push_back(Make(*box, box->Radius(), Thing::Kind::BOX, {box->OutfitType() && box->OutfitType()->FlotsamSprite()
				? box->OutfitType()->DisplayName() : words("layer: box", {})}, player, words));
	return things;
}



vector<const void *> Around::Chosen(const PlayerInfo &player)
{
	const Ship &flagship = *player.Flagship();
	const Body *ship = flagship.GetTargetShip().get();
	const Body *asteroid = flagship.GetTargetAsteroid().get();
	const Body *stellar = flagship.GetTargetStellar();
	// Without a route the key to jump chooses a system by itself.
	return {ship, asteroid, stellar, player.HasTravelPlan() ? player.TravelPlan().back() : flagship.GetTargetSystem()};
}



const string &Around::NameOf(const Ship &ship)
{
	return ship.GivenName().empty() ? ship.DisplayModelName() : ship.GivenName();
}
