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

#include "../Command.h"
#include "../Engine.h"
#include "../Flotsam.h"
#include "../GameData.h"
#include "../Government.h"
#include "../Interface.h"
#include "../Minable.h"
#include "../Outfit.h"
#include "../Personality.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Preferences.h"
#include "../ship/ResourceLevels.h"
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
#include <utility>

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

	bool IsThere(const Ship &ship, const PlayerInfo &player)
	{
		return &ship != player.Flagship() && ship.GetSystem() == player.GetSystem()
			&& (ship.IsTargetable() || ship.IsYours()) && !ship.IsDestroyed();
	}

	bool IsAttacker(const Ship &ship)
	{
		const shared_ptr<const Ship> target = ship.GetTargetShip();
		return Around::KindOf(ship) == Thing::Kind::ENEMY && target && target->IsYours();
	}

	// What keeps this ship of the fleet from the jump that the player has begun, as the colours of the fleet have it. But
	// a fighter that has a bay goes into it first.
	string Obstacle(const Ship &ship, const PlayerInfo &player, const Wording::Words &words)
	{
		const shared_ptr<const Ship> parent = ship.GetParent();
		if(!player.Flagship()->Commands().Has(Command::JUMP) || ship.IsDisabled() || ship.IsHyperspacing()
				|| (parent && parent->CanCarry(ship)))
			return {};
		if(!ship.JumpsRemaining())
			return words("layer: cannot jump", {});
		return ship.IsReadyToJump(true) ? string() : words("layer: not ready", {});
	}

	// Who a ship is.
	vector<string> Names(const Ship &ship, const Wording::Words &words)
	{
		return {ship.GivenName(), ship.DisplayModelName(), ship.IsYours() ? string() : ship.GetGovernment()->DisplayName(),
			ship.GetPersonality().IsTarget() ? words("layer: wanted", {}) : string()};
	}

	Thing Vessel(const Ship &ship, const PlayerInfo &player, const Wording::Words &words)
	{
		const Thing::Kind kind = Around::KindOf(ship);
		vector<string> parts = Names(ship, words);
		if(IsAttacker(ship))
			parts.push_back(words("layer: attacks", {}));
		if(kind == Thing::Kind::OWN)
			parts.push_back(ship.IsDisabled() ? words("layer: disabled", {}) : Obstacle(ship, player, words));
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
				const string text = Wording::Together({Around::NameOf(*system, player, words),
					isNext ? words("layer: next jump", {}) : string()});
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
		if(IsThere(*ship, player))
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



string Around::NameOf(const System &system, const PlayerInfo &player, const Wording::Words &words)
{
	return player.KnowsName(system) ? system.DisplayName() : words("layer: unknown system", {});
}



Thing::Kind Around::KindOf(const Ship &ship)
{
	if(ship.IsYours() || (ship.GetPersonality().IsEscort() && !ship.GetGovernment()->IsEnemy()))
		return Thing::Kind::OWN;
	if(ship.IsDisabled())
		return Thing::Kind::WRECK;
	return ship.GetGovernment()->IsEnemy() ? Thing::Kind::ENEMY : Thing::Kind::OTHER;
}



vector<Thing> Around::Attackers(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	vector<Thing> things;
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(IsThere(*ship, player) && IsAttacker(*ship))
			// That it is an enemy is told by what it does.
			things.push_back(Make(*ship, ship->Radius(), Thing::Kind::OTHER, Names(*ship, words), player, words));
	ranges::sort(things, {}, [](const Thing &thing) { return hypot(thing.x, thing.y); });
	return things;
}



vector<string> Around::Wanted(const Engine &engine, const PlayerInfo &player)
{
	vector<string> names;
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(IsThere(*ship, player) && ship->GetPersonality().IsTarget())
			names.push_back(NameOf(*ship));
	return names;
}



vector<string> Around::Effects(const Ship &ship, const Wording::Words &words)
{
	const ResourceLevels now = ship.AvailableResources();
	const double shields = ship.MaxShields() > 0. ? 1. : 0.;
	const double tank = ship.MaxFuel() > 0. ? 1. : 0.;
	// As the game has it, what works on shields or fuel does nothing to a ship without them.
	const vector<pair<string, double>> levels = {{words("layer: burning", {}), now.burning},
		{words("layer: corroding", {}), now.corrosion}, {words("layer: discharging", {}), now.discharge * shields},
		{words("layer: disrupted", {}), now.disruption * shields}, {words("layer: ionized", {}), now.ionization},
		{words("layer: leaking", {}), now.leakage * tank}, {words("layer: scrambled", {}), now.scrambling},
		{words("layer: slowed", {}), now.slowness}};
	const double least = GameData::Interfaces().Get("layer")->GetValue("least effect");
	vector<string> effects;
	for(const auto &[effect, level] : levels)
		if(level >= least)
			effects.push_back(effect);
	if(ship.NeedsEnergy())
		effects.push_back(words("layer: powerless", {}));
	return effects;
}



map<string, vector<string>> Around::Obstacles(const Engine &engine, const PlayerInfo &player,
	const Wording::Words &words)
{
	map<string, vector<string>> obstacles;
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(IsThere(*ship, player) && KindOf(*ship) == Thing::Kind::OWN)
			if(const string obstacle = Obstacle(*ship, player, words); !obstacle.empty())
				obstacles[obstacle].push_back(NameOf(*ship));
	return obstacles;
}
