/* Board.cpp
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

#include "Board.h"

#include "Around.h"
#include "Job.h"
#include "Keys.h"
#include "Loose.h"
#include "../Mission.h"
#include "../MissionPanel.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../System.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <utility>

using namespace std;

namespace {
	using Kind = Trail::Kind;

	// How the jobs stand, for each kind of order that the game has: with the best first, and with the worst.
	const array BEST = {"layer: by name", "layer: best paid", "layer: nearest first", "layer: along first"};
	const array WORST = {"layer: from the end", "layer: worst paid", "layer: farthest first", "layer: along last"};
	static_assert(BEST.size() == static_cast<size_t>(PlayerInfo::CONVENIENT) + 1);
	static_assert(WORST.size() == BEST.size());
}



void Board::Open(MissionPanel &panel, bool isAtTop)
{
	this->panel = &panel;
	Course::Open(panel);
	Renew(isAtTop);
}



void Board::Follow(const Wording::Words & /* words */)
{
	if(selected != panel->Selected() || groups != Lists(panel->player))
		Renew(false);
}



optional<string> Board::Press(SDL_Keycode key, Uint16 mod, const string &refusal, const Wording::Words &words)
{
	if(Way().IsEmpty())
		return nullopt;
	string text;
	if(Keys::WayOf(key, mod) == Keys::Way::ENTER)
		text = Way().Inside() ? Go(mod & KMOD_SHIFT, refusal, words) : GoFromList(mod & KMOD_SHIFT, refusal, words);
	else if(Keys::LeapOf(key, mod) == Keys::Leap::HOME)
		Way().Open(groups);
	else if(!Walk(key, mod, words))
		return nullopt;
	Select();
	// The route may lead past other jobs than before.
	if(!Way().Inside())
		panel->player.SortAvailable();
	return text;
}



string Board::Do(Use use, size_t value, const Wording::Words &words)
{
	switch(use)
	{
	case Use::ORDER:
		Reorder(static_cast<Told>(value));
		return {};
	case Use::ACCEPT:
		return words("layer: accepted", {{"<name>", panel->Selected()->DisplayName()}});
	default:
		return words("layer: not in list", {});
	}
}



Read Board::Tell(const Picture &picture, const Wording::Words &words) const
{
	Read now = TellPlace(picture, words);
	const vector<Read::Value> room = Room(picture, words);
	now.values.insert(ranges::find_if(now.values, &Read::Value::isButton), room.begin(), room.end());
	if(Way().IsEmpty() || Way().Inside())
		return now;
	now.explanation = Legend(picture, words);
	if(Way().Here().kind == Kind::OFFERED)
		now.title = Wording::Together({now.title, Order(words)});
	AddValues(now, words);
	for(const Trail::Group &group : groups)
	{
		const string list = Wording::Together({Map::Called(group.kind, words), to_string(group.places.size())});
		if(group.kind != Way().Here().kind && !group.places.empty())
			now.others.push_back(words("layer: other list", {{"<list>", list}}));
	}
	Trail behind = Way();
	behind.Into(Asked(words).Inside(behind));
	if(behind.Inside())
		now.uses.push_back(words("layer: into", {}));
	return now;
}



vector<Read::Value> Board::Room(const Picture &picture, const Wording::Words &words)
{
	// The map goes by behind it, with pictures of its own.
	Picture beside;
	beside.buttons = picture.buttons;
	const string name = words("layer: beside jobs", {});
	ranges::copy_if(picture.texts, back_inserter(beside.texts), [&name](const Picture::Text &text) {
		return text.list == name; });
	vector<Read::Value> room;
	for(const Loose &loose : Loose::In(beside, {}, words))
		room.push_back({loose.name, 0, false, loose.text});
	return room;
}



vector<Trail::Group> Board::Lists(const PlayerInfo &player)
{
	const auto Place = [](const Mission &mission) -> Trail::Place {
		return {mission.Destination()->GetSystem(), mission.Destination(), &mission}; };
	Trail::Group offered = {Kind::OFFERED, {}};
	ranges::transform(player.AvailableJobs(), back_inserter(offered.places), Place);
	// The game puts those that come only once before the others as well, in one list.
	Trail::Group stories = {Kind::STORIES, {}};
	Trail::Group taken = {Kind::TAKEN, {}};
	for(const Mission &mission : player.Missions() | views::filter(&Mission::IsVisible))
		(mission.IsUnique() ? stories : taken).places.push_back(Place(mission));
	return {offered, stories, taken};
}



void Board::Renew(bool isAtTop)
{
	groups = Lists(panel->player);
	Way().Open(groups);
	if(const Mission *mission = panel->Selected(); mission && !isAtTop)
		Way().To(mission);
	Select();
}



void Board::Reorder(Told value)
{
	PlayerInfo &player = panel->player;
	const auto by = value == Told::DISTANCE ? PlayerInfo::SPEED
		: value == Told::ALONG ? PlayerInfo::CONVENIENT : PlayerInfo::PAY;
	// The game calls it ascending if the least comes first, but by name if A does.
	const bool isSame = player.GetAvailableSortType() == by;
	const auto type = isSame && player.ShouldSortAscending() ? PlayerInfo::ABC : by;
	while(player.GetAvailableSortType() != type)
		player.NextAvailableSortType();
	if(player.ShouldSortAscending() != isSame)
		player.ToggleSortAscending();
	groups = Lists(panel->player);
	Way().Open(groups);
	Select();
}



string Board::GoFromList(bool isAdded, const string &refusal, const Wording::Words &words)
{
	const Trail list = Way();
	// What is marked on the map stays there, also when nothing but the end is left.
	if(!list.At().mission->IsSatisfied(panel->player, true))
		Way().Into(Asked(words).Inside(list));
	string text;
	if(Way().Here().kind != Kind::STOPS)
	{
		Way() = list;
		text = Go(isAdded, refusal, words);
	}
	// No route leads to where the player is.
	else if(const Trail::Place stop = Way().At(); stop.system == &panel->playerSystem && !stop.planet)
		text = Nearest({Kind::STOPS, {stop}}, words);
	// What the game writes on the map is about the end.
	else
		text = Go(isAdded, words("layer: no way to",
			{{"<names>", Around::NameOf(*stop.system, panel->player, words)}}), words);
	Way() = list;
	return text;
}



void Board::Select()
{
	// From the places behind it the picture goes along, and it stays what is selected.
	if(!Way().IsEmpty() && !Way().Inside())
		panel->Choose(*Way().At().mission);
	selected = panel->Selected();
}



string Board::Order(const Wording::Words &words) const
{
	const PlayerInfo &player = panel->player;
	const auto type = player.GetAvailableSortType();
	const bool isBest = player.ShouldSortAscending() == (type == PlayerInfo::ABC);
	return words((isBest ? BEST : WORST).at(type), {});
}



void Board::AddValues(Read &now, const Wording::Words &words) const
{
	const Trail::Place &place = Way().At();
	const Job job(*place.mission, panel->player, panel->distance, words);
	const Map map = Asked(words);
	vector<Trail::Place> stops = Job::Stops(*place.mission);
	map.Sort(stops);
	const array told = {pair(Told::PAYMENT, job.Payment()), pair(Told::DISTANCE, map.Far(*place.system)),
		pair(Told::LOAD, job.Load()), pair(Told::TIME, job.Deadline()), pair(Told::ALONG, job.Along()),
		pair(Told::STOPS, stops.empty() ? string() : Nearest({Kind::STOPS, stops}, words))};
	vector<Read::Value> values;
	for(const auto &[number, text] : told)
		if(!text.empty())
			values.push_back({{}, static_cast<size_t>(number), false, text});
	// What the game writes of it comes first.
	const bool hasText = !place.mission->Description().empty();
	now.values.insert(now.values.begin() + hasText, values.begin(), values.end());
	for(Read::Value &value : now.values | views::take(values.size() + hasText))
	{
		value.isOfRow = true;
		// What a key changes there it says itself.
		value.isQuiet = true;
	}
}
