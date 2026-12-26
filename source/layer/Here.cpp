/* Here.cpp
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

#include "Here.h"

#include "../AI.h"
#include "Around.h"
#include "../Command.h"
#include "../Engine.h"
#include "../Government.h"
#include "Lookout.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../RoutePlan.h"
#include "../Ship.h"
#include "../ShipEvent.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../SystemEntry.h"
#include "Thing.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <ranges>
#include <set>
#include <utility>

using namespace std;

namespace {
	// The planets here where the player has to land for a mission, if nothing else is left of it. Who flies along or
	// brings the cargo can still be on the way.
	string Missions(const PlayerInfo &player, const Wording::Words &words)
	{
		vector<string> names;
		for(const Mission &mission : player.Missions())
		{
			if(!mission.IsVisible() || mission.IsFailed())
				continue;
			set<const Planet *> planets = mission.Stopovers();
			if(mission.IsSatisfied(player, true))
				planets.insert(mission.Destination());
			for(const Planet *planet : planets)
				if(planet->IsInSystem(player.GetSystem()) && planet->IsAccessible(player.Flagship())
						&& ranges::find(names, planet->DisplayName()) == names.end())
					names.push_back(planet->DisplayName());
		}
		return names.empty() ? string() : words("layer: mission", {{"<planets>", Wording::Together(names)}});
	}

	// The ships here that a mission is about, and how many enemies there are, with where the nearest is.
	vector<string> Ships(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		vector<string> texts;
		if(const vector<string> names = Around::Wanted(engine, player); !names.empty())
			texts.push_back(words("layer: mission ships", {{"<names>", Wording::Together(names)}}));
		vector<Thing> things = Around::Look(engine, player, words);
		erase_if(things, [](const Thing &thing) { return thing.kind != Thing::Kind::ENEMY; });
		if(things.empty())
			return texts;
		Thing nearest = *ranges::min_element(things, {}, [](const Thing &thing) { return hypot(thing.x, thing.y); });
		nearest.kind = Thing::Kind::BODY;
		nearest.text = Wording::Together({words("layer: enemies", {}), to_string(things.size())});
		texts.push_back(Lookout::Tell({nearest}, nearest.id, words));
		return texts;
	}

	// How many jumps of the route the ship has the fuel for.
	size_t Reach(const PlayerInfo &player)
	{
		const Ship &flagship = *player.Flagship();
		// What a jump has taken already counts, as on the map.
		double fuel = flagship.FuelLevel() + flagship.FuelUsedForHyperspacing();
		const System *from = player.GetSystem();
		size_t count = 0;
		for(const System *to : player.TravelPlan() | views::reverse)
		{
			fuel -= RoutePlan(*exchange(from, to), *to, &player).RequiredFuel();
			if(fuel < 0.)
				break;
			++count;
		}
		return count;
	}

	string Route(const PlayerInfo &player, const Wording::Words &words)
	{
		if(!player.HasTravelPlan())
			return {};
		const vector<const System *> &plan = player.TravelPlan();
		const Planet *planet = player.TravelDestination();
		const string end = Wording::Together({planet && planet->IsInSystem(plan.front()) ? planet->DisplayName() : string(),
			Around::NameOf(*plan.front(), player, words)});
		const string route = words("layer: route", {{"<end>", end}, {"<number>", to_string(plan.size())},
			{"<reach>", to_string(Reach(player))}});
		return plan.size() == 1 ? route
			: Wording::Together({route, words("layer: next", {{"<system>", Around::NameOf(*plan.back(), player, words)}})});
	}

	// Where the ship can take fuel here, if it has too little to go on.
	string Fuel(const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		if(flagship.FuelLevel() >= flagship.JumpNavigation().JumpFuel() && Reach(player) == player.TravelPlan().size())
			return {};
		vector<string> names;
		for(const StellarObject &object : player.GetSystem()->Objects())
			if(object.HasValidPlanet() && object.GetPlanet()->HasFuelFor(flagship))
				names.push_back(object.DisplayName());
		return names.empty() ? string() : words("layer: fuel here", {{"<planets>", Wording::Together(names)}});
	}

	// What the ship does by itself, and the keys that would have it do something else.
	vector<string> Ways(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const Command &autopilot = engine.GetAI().Autopilot();
		const Ship &flagship = *player.Flagship();
		vector<string> texts;
		if(const StellarObject *object = flagship.GetTargetStellar(); object && object->GetPlanet()->CanLand(flagship))
			texts.push_back(words(autopilot.Has(Command::LAND) ? "layer: lands" : "layer: land",
				{{"<name>", object->DisplayName()}}));
		const bool isJumping = autopilot.Has(Command::JUMP | Command::FLEET_JUMP);
		const System *next = player.HasTravelPlan() ? player.TravelPlan().back() : flagship.GetTargetSystem();
		// In the frame of the arrival the autopilot does not know yet that it is there.
		if(isJumping && next)
			texts.push_back(words("layer: jumps to", {{"<system>", Around::NameOf(*next, player, words)}}));
		if(!player.HasTravelPlan())
			texts.push_back(words("layer: map", {}));
		else if(!isJumping)
		{
			texts.push_back(words("layer: jump", {}));
			if(ranges::any_of(player.Ships(), [&flagship](const shared_ptr<Ship> &ship) {
					return ship.get() != &flagship && !ship->IsParked() && !ship->IsDestroyed(); }))
				texts.push_back(words("layer: fleet jump", {}));
		}
		if(engine.IsPaused())
			texts.push_back(words("layer: go on", {}));
		return texts;
	}
}



string Here::Name(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	const System &system = *player.GetSystem();
	return Wording::Sentences({words("layer: in space", {{"<system>", system.DisplayName()},
		{"<government>", system.GetGovernment()->DisplayName()}}),
		engine.IsPaused() ? words("layer: paused", {}) : string()});
}



string Here::Tell(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	vector<string> texts = {Name(engine, player, words), Missions(player, words)};
	ranges::copy(Ships(engine, player, words), back_inserter(texts));
	texts.push_back(Route(player, words));
	texts.push_back(Fuel(player, words));
	if(const string names = Around::Commanded(player); !names.empty())
		texts.push_back(words("layer: orders to", {{"<names>", names}}));
	ranges::copy(Ways(engine, player, words), back_inserter(texts));
	return Wording::Sentences(texts);
}



optional<vector<string>> Here::Arrival(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	// The game has the same event for it when the ship has taken off.
	const auto IsArrival = [&player](const ShipEvent &event) {
		return (event.Type() & ShipEvent::JUMP) && event.Actor().get() == player.Flagship();
	};
	if(ranges::none_of(engine.Events(), IsArrival))
		return nullopt;

	vector<string> reasons = Ships(engine, player, words);
	const Command &autopilot = engine.GetAI().Autopilot();
	// From a planet nothing passes by unheard, and a ship that lands by itself is where the player sent it.
	if(player.GetSystemEntry() != SystemEntry::TAKE_OFF && !autopilot.Has(Command::LAND))
	{
		if(const string missions = Missions(player, words); !missions.empty())
			reasons.insert(reasons.begin(), missions);
		// Without a route or the fuel for it the ship comes to a stop here, and the game says so.
		else if(!autopilot.Has(Command::JUMP | Command::FLEET_JUMP))
			return reasons;
	}
	return reasons.empty() ? nullopt : optional(reasons);
}
