/* Chart.cpp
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

#include "Chart.h"

#include "Around.h"
#include "../DistanceMap.h"
#include "Keys.h"
#include "../MapDetailPanel.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "Route.h"
#include "../StellarObject.h"
#include "../System.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>
#include <utility>

using namespace std;

namespace {
	// A good has a name of its own, and what else colours the map one from us.
	string NameOf(const string &value, const Wording::Words &words)
	{
		const string name = words(value, {});
		return name.empty() ? value : name;
	}
}



void Chart::Open(MapDetailPanel &map, const System *at, const Wording::Words &words)
{
	this->map = &map;
	plan = map.player.TravelPlan();
	coloring = make_unique<Coloring>(map);
	order.clear();
	trail.Open(Places(words));
	if(at)
		trail.To(at, Trail::Kind::MISSIONS);
	map.selectedSystem = trail.At().system;
}



void Chart::Close(const MapDetailPanel &map)
{
	if(this->map == &map)
		this->map = nullptr;
}



bool Chart::IsOn(const Panel *panel) const
{
	return panel && panel == map;
}



void Chart::Follow(const Wording::Words &words)
{
	if(plan != map->player.TravelPlan())
	{
		plan = map->player.TravelPlan();
		trail.Renew(Places(words));
	}
	const Planet *planet = map->selectedPlanet;
	if(map->selectedSystem == trail.At().system && (!planet || planet == trail.At().planet))
		return;
	trail.To(map->selectedSystem, Trail::Kind::ROUTE);
	if(planet)
	{
		trail.Into(Asked(words).Inside(trail));
		trail.To(planet);
	}
}



optional<string> Chart::Press(SDL_Keycode key, Uint16 mod, const string &refusal, const Wording::Words &words)
{
	if(Keys::WayOf(key, mod) == Keys::Way::ENTER)
		return Go(mod & KMOD_SHIFT, refusal, words);
	if(Walk(key, mod, words))
	{
		Look(trail.At().system);
		return string();
	}
	// The game goes on from the end of the route only if that is what it has chosen.
	if(Keys::IsLink(key))
		Look(plan.empty() ? &map->playerSystem : plan.front());
	return nullopt;
}



string Chart::Do(Use use, const string &value, const Wording::Words &words)
{
	switch(use)
	{
	case Use::ORDER:
		Reorder(value, words);
		return {};
	case Use::MISSIONS:
		return PassAll(words);
	case Use::SEND:
		return Send(words);
	case Use::CALL_BACK:
		return words(map->player.HasEscortDestination() ? "layer: called back" : "layer: not sent", {});
	default:
		return words("layer: not found", {});
	}
}



void Chart::Tell(Read &now, const string &legend, const Wording::Words &words) const
{
	const PlayerInfo &player = map->player;
	const Map places = Asked(words);
	const Trail::Group &here = trail.Here();
	const string count = to_string(here.places.size());
	now.list = words("layer: systems", {});
	now.title = places.Title(trail);
	if(here.kind == Trail::Kind::SYSTEMS && !trail.Inside() && !order.empty())
		now.title = words(isHighest ? "layer: highest first" : "layer: lowest first",
			{{"<group>", now.title}, {"<value>", NameOf(order, words)}});
	now.count = count;
	now.thing = places.Name(trail);
	if(const Government *government = trail.At().government)
		now.thing = Wording::Together({now.thing, coloring->Standing(*government, words)});
	now.row = Wording::Together({now.thing, places.About(trail),
		here.kind == Trail::Kind::ROUTE ? Route::Leg(trail.Number(), player, words) : string()});
	now.position = words("layer: position", {{"<number>", to_string(trail.Number() + 1)}, {"<count>", count}});

	const string plan = Route::Tell(player, words);
	const string route = plan.empty() ? words("layer: no plan", {}) : plan;
	vector<Read::Value> values;
	now.first = coloring->Now();
	if(here.kind < Trail::Kind::GOVERNMENTS || here.kind == Trail::Kind::EXITS)
		for(const Coloring::Shade &shade : coloring->Of(*trail.At().system, words))
		{
			values.push_back({shade.name, 0, false, shade.text});
			values.back().isOfRow = true;
			// What a key changes there it says itself.
			values.back().isQuiet = true;
			if(shade.name == now.first)
				values.back().explanation = legend;
		}
	if(const string description = Wording::Plain(Map::Description(trail, player)); !description.empty())
		values.push_back({{}, 0, false, description});
	values.push_back({"layer: route group", 0, false, route});
	now.values.insert(now.values.begin(), values.begin(), values.end());
	if(!trail.At().government && (trail.At().system != &map->playerSystem || trail.At().planet))
		now.uses = {words("layer: enter", {{"<use>", words("layer: plan", {})}})};
	now.others = {words("layer: you are in", {{"<system>", map->playerSystem.DisplayName()}}), route};
}



void Chart::Color(const string &value)
{
	coloring->Set(value);
}



Map Chart::Asked(const Wording::Words &words) const
{
	return Map(map->player, map->distance, map->specialSystem, words);
}



bool Chart::Walk(SDL_Keycode key, Uint16 mod, const Wording::Words &words)
{
	const Keys::Way way = Keys::WayOf(key, mod);
	const Keys::Leap leap = Keys::LeapOf(key, mod);
	if(way == Keys::Way::UP || way == Keys::Way::DOWN)
		trail.Go(way == Keys::Way::DOWN);
	else if(way == Keys::Way::RIGHT)
		trail.Into(Asked(words).Inside(trail));
	else if(way == Keys::Way::LEFT)
		trail.Out();
	else if(leap == Keys::Leap::HOME)
		trail.To(&map->playerSystem, Trail::Kind::SYSTEMS);
	else if(leap != Keys::Leap::NONE)
		trail.Turn(leap == Keys::Leap::NEXT);
	else
		return false;
	return true;
}



void Chart::Look(const System *system)
{
	map->selectedSystem = system;
	// What was chosen in the system before this one.
	map->selectedPlanet = nullptr;
	map->UpdateCache();
	map->CenterOnSystem(system);
}



string Chart::Go(bool isAdded, const string &refusal, const Wording::Words &words)
{
	PlayerInfo &player = map->player;
	// A government is no place.
	if(trail.At().government)
		return {};
	const System &system = *trail.At().system;
	if(&system != &map->playerSystem && !map->distance.HasRoute(system))
	{
		// The nearest to it that is known.
		const auto known = map->distance.Systems();
		const auto nearest = ranges::min_element(known, {}, [&system](const System *it) {
			return it->Position().Distance(system.Position()); });
		if(nearest == known.end())
			return refusal;
		trail.To(*nearest, Trail::Kind::SYSTEMS);
		Look(*nearest);
		return Wording::Sentences({refusal, words("layer: nearest", {})});
	}
	const Planet *landing = Asked(words).Landing(trail);
	const bool isAfter = isAdded && player.HasTravelPlan();
	// A planet in the system where the player is needs no route.
	if(trail.At().planet && &system == &map->playerSystem && !isAfter)
	{
		if(!landing || landing == player.GetPlanet())
			return {};
		player.SetTravelDestination(landing);
		return words("layer: land", {{"<name>", landing->DisplayName()}});
	}
	map->Select(&system, isAdded ? KMOD_SHIFT : KMOD_NONE);
	// From the end of the route no way may lead there.
	if(isAfter && player.TravelPlan().front() != &system)
		return words("layer: no way to", {{"<names>", Around::NameOf(system, player, words)}});
	player.SetTravelDestination(landing);
	return {};
}



vector<Trail::Group> Chart::Places(const Wording::Words &words) const
{
	vector<Trail::Group> groups = Asked(words).Places();
	if(order.empty())
		return groups;
	// What is equal stays as it is, nearest first. Where no way is known comes after what the player can reach, and what
	// has no such value last.
	vector<Trail::Place> &systems = ranges::find(groups, Trail::Kind::SYSTEMS, &Trail::Group::kind)->places;
	std::map<const System *, tuple<bool, bool, double>> heights;
	for(const Trail::Place &place : systems)
	{
		const optional<double> height = coloring->Height(*place.system, order);
		heights[place.system] = {!height, !map->distance.HasRoute(*place.system),
			isHighest ? -height.value_or(0.) : height.value_or(0.)};
	}
	ranges::stable_sort(systems, {}, [&heights](const Trail::Place &place) { return heights.at(place.system); });
	return groups;
}



void Chart::Reorder(const string &value, const Wording::Words &words)
{
	// The route and a description are no value of all systems.
	if(value.empty())
		return;
	const pair<string, bool> before(order, isHighest);
	const bool isSame = order == value;
	order = isSame && !isHighest ? string() : value;
	isHighest = !isSame;
	const vector<Trail::Group> groups = Places(words);
	const System *first = ranges::find(groups, Trail::Kind::SYSTEMS, &Trail::Group::kind)->places.front().system;
	// There is no order in what no system has a height for, such as the governments.
	if(!order.empty() && !coloring->Height(*first, order))
	{
		tie(order, isHighest) = before;
		return;
	}
	trail.Renew(groups);
	trail.To(first, Trail::Kind::SYSTEMS);
	Look(first);
}



string Chart::PassAll(const Wording::Words &words)
{
	const PlayerInfo &player = map->player;
	set<const System *> left;
	for(const Trail::Place &place : Map::Asking(player))
		left.insert(place.system);
	const System *from = &map->playerSystem;
	left.erase(from);
	for(bool isAdded = false; !left.empty(); isAdded = true)
	{
		const DistanceMap distance(player, from);
		const auto nearest = ranges::min_element(left, {}, [&distance](const System *system) {
			return pair(!distance.HasRoute(*system), distance.Days(*system)); });
		if(!distance.HasRoute(**nearest))
			break;
		from = *nearest;
		map->Select(from, isAdded ? KMOD_SHIFT : KMOD_NONE);
		left.erase(nearest);
	}
	vector<string> names(left.size());
	ranges::transform(left, names.begin(), [&player, &words](const System *system) {
		return Around::NameOf(*system, player, words); });
	return names.empty() ? string() : words("layer: no way to", {{"<names>", Wording::Together(names)}});
}



string Chart::Send(const Wording::Words &words)
{
	const Trail::Place &place = trail.At();
	const System &system = *place.system;
	const StellarObject *planet = place.planet ? system.FindStellar(place.planet) : nullptr;
	if(place.government || !map->SendFleet(planet ? planet->Position() : Point()))
		return {};
	const string names = Around::Commanded(map->player);
	const string goal = Wording::Together({planet ? place.planet->DisplayName() : string(), system.DisplayName()});
	return Wording::Sentences({words(names.empty() ? "layer: orders to all" : "layer: orders to", {{"<names>", names}}),
		words("layer: flies to", {{"<place>", goal}})});
}
