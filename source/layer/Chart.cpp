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



void Chart::Open(MapDetailPanel &panel, const System *at, const Wording::Words &words)
{
	this->panel = &panel;
	Course::Open(panel);
	plan = panel.player.TravelPlan();
	coloring = make_unique<Coloring>(panel);
	order.clear();
	Way().Open(Places(words));
	if(at)
		Way().To(at, Trail::Kind::MISSIONS);
	panel.selectedSystem = Way().At().system;
}



void Chart::Follow(const Wording::Words &words)
{
	if(plan != panel->player.TravelPlan())
	{
		plan = panel->player.TravelPlan();
		Way().Renew(Places(words));
	}
	const Planet *planet = panel->selectedPlanet;
	if(panel->selectedSystem == Way().At().system && (!planet || planet == Way().At().planet))
		return;
	Way().To(panel->selectedSystem, Trail::Kind::ROUTE);
	if(planet)
	{
		Way().Into(Asked(words).Inside(Way()));
		Way().To(planet);
	}
}



optional<string> Chart::Press(SDL_Keycode key, Uint16 mod, const string &refusal, const Wording::Words &words)
{
	if(Keys::WayOf(key, mod) == Keys::Way::ENTER)
		return Go(mod & KMOD_SHIFT, refusal, words);
	if(Walk(key, mod, words))
		return string();
	// The game goes on from the end of the route only if that is what it has chosen.
	if(Keys::IsLink(key))
		Look(plan.empty() ? &panel->playerSystem : plan.front());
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
		return words(panel->player.HasEscortDestination() ? "layer: called back" : "layer: not sent", {});
	default:
		return words("layer: not found", {});
	}
}



Read Chart::Tell(const Picture &picture, const Wording::Words &words) const
{
	Read now = TellPlace(picture, words);
	const Trail::Kind kind = Way().Here().kind;
	if(kind == Trail::Kind::SYSTEMS && !Way().Inside() && !order.empty())
		now.title = words(isHighest ? "layer: highest first" : "layer: lowest first",
			{{"<group>", now.title}, {"<value>", NameOf(order, words)}});
	if(const Government *government = Way().At().government)
		now.row = now.thing = Wording::Together({now.thing, coloring->Standing(*government, words)});

	now.first = coloring->Now();
	if(kind >= Trail::Kind::GOVERNMENTS && kind != Trail::Kind::EXITS)
		return now;
	vector<Read::Value> values;
	for(const Coloring::Shade &shade : coloring->Of(*Way().At().system, words))
	{
		values.push_back({shade.name, 0, false, shade.text});
		values.back().isOfRow = true;
		// What a key changes there it says itself.
		values.back().isQuiet = true;
		if(shade.name == now.first)
			values.back().explanation = Legend(picture, words);
	}
	now.values.insert(now.values.begin(), values.begin(), values.end());
	return now;
}



void Chart::Color(const string &value)
{
	coloring->Set(value);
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
		heights[place.system] = {!height, !panel->distance.HasRoute(*place.system),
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
	Way().Renew(groups);
	Way().To(first, Trail::Kind::SYSTEMS);
	Look(first);
}



string Chart::PassAll(const Wording::Words &words)
{
	const PlayerInfo &player = panel->player;
	set<const System *> left;
	for(const Trail::Place &place : Map::Asking(player))
		left.insert(place.system);
	const System *from = &panel->playerSystem;
	left.erase(from);
	for(bool isAdded = false; !left.empty(); isAdded = true)
	{
		const DistanceMap distance(player, from);
		const auto nearest = ranges::min_element(left, {}, [&distance](const System *system) {
			return pair(!distance.HasRoute(*system), distance.Days(*system)); });
		if(!distance.HasRoute(**nearest))
			break;
		from = *nearest;
		panel->Select(from, isAdded ? KMOD_SHIFT : KMOD_NONE);
		left.erase(nearest);
	}
	vector<string> names(left.size());
	ranges::transform(left, names.begin(), [&player, &words](const System *system) {
		return Around::NameOf(*system, player, words); });
	return names.empty() ? string() : words("layer: no way to", {{"<names>", Wording::Together(names)}});
}



string Chart::Send(const Wording::Words &words)
{
	const Trail::Place &place = Way().At();
	const System &system = *place.system;
	const StellarObject *planet = place.planet ? system.FindStellar(place.planet) : nullptr;
	if(place.government || !panel->SendFleet(planet ? planet->Position() : Point()))
		return {};
	const string names = Around::Commanded(panel->player);
	const string goal = Wording::Together({planet ? place.planet->DisplayName() : string(), system.DisplayName()});
	return Wording::Sentences({words(names.empty() ? "layer: orders to all" : "layer: orders to", {{"<names>", names}}),
		words("layer: flies to", {{"<place>", goal}})});
}
