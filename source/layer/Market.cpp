/* Market.cpp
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

#include "Market.h"

#include "Around.h"
#include "Keys.h"
#include "../MapOutfitterPanel.h"
#include "../MapShipyardPanel.h"
#include "../PlayerInfo.h"
#include "../System.h"

#include <algorithm>
#include <array>
#include <cstddef>

using namespace std;

namespace {
	// The names of the values that tell where an article is, in the order of its groups.
	const array NAMES = {"layer: for sale", "layer: mined", "layer: in storage"};
}



void Market::Open(MapSalesPanel &map, const MapOutfitterPanel *outfits, const MapShipyardPanel *ships,
	const Wording::Words &words)
{
	this->map = &map;
	this->outfits = outfits;
	this->ships = ships;
	course.Open(map);
	before = nullptr;
	Renew(words);
}



void Market::Close(const MapSalesPanel &map)
{
	if(this->map == &map)
		this->map = nullptr;
}



bool Market::IsOn(const Panel *panel) const
{
	return panel && panel == map;
}



bool Market::IsAmongPlaces(const Panel *panel) const
{
	return IsOn(panel) && before;
}



void Market::Follow(const Wording::Words &words)
{
	if(Chosen() == article)
		return;
	if(before)
		Leave();
	Renew(words);
}



optional<string> Market::Press(SDL_Keycode key, Uint16 mod, const string &refusal, const Wording::Words &words)
{
	const Keys::Way way = Keys::WayOf(key, mod);
	if(before)
	{
		if(way == Keys::Way::ENTER)
			return course.Go(mod & KMOD_SHIFT, refusal, words);
		if(way != Keys::Way::LEFT || course.trail.Inside())
			return course.Walk(key, mod, words) ? optional<string>(string()) : nullopt;
		Leave();
		return string();
	}
	if((way != Keys::Way::RIGHT && way != Keys::Way::ENTER) || !HasPlaces())
		return nullopt;
	Enter();
	return way == Keys::Way::ENTER ? GoToNearest(mod & KMOD_SHIFT, words) : string();
}



string Market::Do(Use use, const Wording::Words &words)
{
	switch(use)
	{
	case Use::FILTER:
		return Filter() ? string() : words("layer: nothing there",
			{{"<system>", Around::NameOf(*map->selectedSystem, map->player, words)}});
	case Use::COMPARE:
		return map->compare < 0 ? words("layer: not compared", {})
			: words("layer: compared", {{"<name>", Wares(map->player, article).Name()}});
	case Use::FIND:
		// The game looks in its list, and that is about the system of the place now.
		if(before)
			Leave();
		return {};
	default:
		return words("layer: not in list", {});
	}
}



Read Market::Tell(const Picture &picture, const Wording::Words &words) const
{
	const PlayerInfo &player = map->player;
	const Wares wares(player, article);
	if(before)
	{
		Read now = course.Tell(picture, words);
		const Trail &trail = course.trail;
		// All of it is new at each place, also where a value of the article stays.
		now.row = now.thing = Wording::Together({now.row, wares.About(trail.Here(), trail.At(), words)});
		now.page = Page(words);
		return now;
	}
	// The rings in the legend tell nothing.
	Picture shown = picture;
	shown.bars.clear();
	Read now(shown, words);
	now.page = Page(words);
	const Wares::Article other = outfits ? Wares::Article{false, outfits->compare}
		: Wares::Article{true, nullptr, ships->compare};
	if(map->compare >= 0 && !(other == article))
	{
		const string list = words("layer: compared list", {});
		Picture compared;
		ranges::copy_if(picture.texts, back_inserter(compared.texts), [&list](const Picture::Text &text) {
			return text.list == list; });
		now.Compare(Wares(player, other).Name(), compared, words);
	}
	AddPlaces(now, Course::Legend(picture, words), words);
	// What a key changes there it says itself.
	for(Read::Value &value : now.values)
		value.isQuiet = value.isOfRow;
	const System &system = *map->selectedSystem;
	if(!wares.Name().empty() && !map->onlyShowSoldHere && wares.IsSold(system))
		now.AddToRow(words("layer: sold in", {{"<system>", Around::NameOf(system, player, words)}}));
	return now;
}



Wares::Article Market::Chosen() const
{
	return outfits ? Wares::Article{false, outfits->selected} : Wares::Article{true, nullptr, ships->selected};
}



void Market::Renew(const Wording::Words &words)
{
	article = Chosen();
	groups = Wares(map->player, article).Places();
	for(Trail::Group &group : groups)
		course.Asked(words).Sort(group.places);
}



bool Market::HasPlaces() const
{
	return !ranges::all_of(groups, [](const Trail::Group &group) { return group.places.empty(); });
}



void Market::Enter()
{
	before = map->selectedSystem;
	course.trail.Open(groups);
	course.Look(course.trail.At().system);
}



void Market::Leave()
{
	course.Look(before);
	before = nullptr;
}



bool Market::Filter()
{
	const Wares all(map->player, {article.isShip});
	const System &system = *map->selectedSystem;
	// Among the places it is about the one where the player is, and first about what that is there for.
	const bool isAnew = before;
	const Trail::Kind kind = isAnew ? course.trail.Here().kind : Trail::Kind::FOR_SALE;
	const bool isKept = kind == Trail::Kind::STORED || kind == Trail::Kind::PARKED;
	const bool wasSold = !isAnew && map->onlyShowSoldHere;
	const bool wasKept = !isAnew && map->onlyShowStorageHere;
	const bool toKept = !wasKept && all.IsKept(system) && (wasSold || isKept || !all.IsSold(system));
	const bool toSold = !toKept && !wasSold && !wasKept && all.IsSold(system);
	if(!toSold && !toKept && !wasSold && !wasKept)
		return false;
	before = nullptr;
	map->Show(toSold, toKept);
	return true;
}



string Market::GoToNearest(bool isAdded, const Wording::Words &words)
{
	const System &nearest = *course.trail.At().system;
	const string where = Where(course.trail.Here(), words);
	const string text = course.Go(isAdded,
		words("layer: no way to", {{"<names>", Around::NameOf(nearest, map->player, words)}}), words);
	Leave();
	// Where the player is no route leads to.
	return text.empty() && &nearest == &map->playerSystem ? where : text;
}



string Market::Page(const Wording::Words &words) const
{
	const System &system = before ? *before : *map->selectedSystem;
	const string name = Around::NameOf(system, map->player, words);
	if(map->onlyShowSoldHere)
		return words(outfits ? "layer: outfits sold" : "layer: ships sold", {{"<system>", name}});
	if(map->onlyShowStorageHere)
		return words(outfits ? "layer: outfits stored" : "layer: ships parked", {{"<system>", name}});
	return words(outfits ? "layer: map of outfits" : "layer: map of ships", {});
}



string Market::Where(const Trail::Group &group, const Wording::Words &words) const
{
	string place = words("layer: nowhere", {});
	if(!group.places.empty())
	{
		Trail nearest;
		nearest.Open({group});
		place = course.Asked(words).Name(nearest);
	}
	if(group.places.size() > 1)
		place = words("layer: several places", {{"<number>", to_string(group.places.size())}, {"<place>", place}});
	return words("layer: value", {{"<name>", Map::Called(group.kind, words)}, {"<value>", place}});
}



void Market::AddPlaces(Read &now, const string &legend, const Wording::Words &words) const
{
	course.AddRoute(now, words);
	vector<Read::Value> values;
	for(size_t i = 0; i < groups.size(); ++i)
	{
		// That it is for sale nowhere has to be known.
		if(i && groups[i].places.empty())
			continue;
		values.push_back({NAMES.at(i), 0, false, Where(groups[i], words)});
		values.back().isOfRow = true;
		values.back().explanation = legend;
	}
	now.first = values.front().name;
	now.values.insert(ranges::find_if_not(now.values, &Read::Value::isInRow), values.begin(), values.end());
	if(HasPlaces())
		now.uses = {words("layer: enter", {{"<use>", words("layer: plan nearest", {})}}), words("layer: into", {})};
}
