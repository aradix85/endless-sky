/* Reader.cpp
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

#include "Reader.h"

#include <algorithm>
#include <iterator>
#include <utility>

using namespace std;

namespace {
	bool IsSame(const Read::Value &a, const Read::Value &b)
	{
		return a.isInRow == b.isInRow && a.name == b.name && a.number == b.number;
	}

	// Of what stands outside the row: what the second one has more, if it has all of the first.
	string Appeared(const vector<Read::Value> &before, const vector<Read::Value> &now)
	{
		const auto Has = [](const vector<Read::Value> &values, const string &text) {
			return ranges::any_of(values, [&text](const Read::Value &value) { return !value.isInRow && value.text == text; });
		};
		vector<string> texts;
		for(const Read::Value &value : before)
			if(!value.isInRow && !Has(now, value.text))
				return {};
		for(const Read::Value &value : now)
			if(!value.isInRow && !Has(before, value.text))
				texts.push_back(value.text);
		return Read::Sentences(texts);
	}
}



void Reader::Open(const string &screen)
{
	name = screen;
	isNew = true;
}



string Reader::Step(const Read &now)
{
	// Another page, or a list of the game: then ours begins anew. Under the title of a list that is empty nothing is said
	// that is not in it.
	if(!now.row.empty() || now.page != last.page || now.title != last.title)
		at.clear();
	if(now.page != last.page)
		kept.reset();
	if(now.row.empty() && now.title.empty() && !At(now) && !now.Things().empty())
		at = now.Things().front().name;
	// On the first picture of another page the game may not have chosen a row yet, so only what stands there twice counts.
	const State state = Now(now);
	if(exchange(last, state) != state)
		return {};

	vector<string> parts;
	if(isNew)
		parts.push_back(name);
	if(isNew || state.page != said.page)
		parts.push_back(state.page);
	if(isNew || state.title != said.title)
		parts.push_back(state.title);
	const bool isOther = !isNew && state.thing != said.thing;
	if(!parts.empty() || isOther || state.chosen != said.chosen)
	{
		isKeptLast = false;
		parts.push_back(isOther ? Other(now) : state.chosen);
	}
	if(!isNew && state.button != said.button)
		parts.push_back(state.button);
	// What comes with another row, page or title belongs to that; this the game tells by itself.
	if(!isNew && !isOther && state.page == said.page && state.title == said.title)
		parts.push_back(Appeared(values, now.values));
	said = state;
	values = now.values;
	isNew = false;
	return Read::Sentences(parts);
}



string Reader::Where(const Read &now)
{
	isKeptLast = false;
	vector<string> parts = {name, now.page, now.title};
	parts.insert(parts.end(), now.columns.begin(), now.columns.end());
	parts.push_back(Now(now).chosen);
	for(const Read::Thing &button : now.buttons)
		parts.push_back(button.text);
	return Read::Sentences(parts);
}



string Reader::Go(const Read &now, bool isForward)
{
	const vector<Read::Thing> &things = now.Things();
	if(things.empty())
		return {};
	auto it = ranges::find(things, at, &Read::Thing::name);
	if(it == things.end())
		it = things.begin();
	else if(it == (isForward ? prev(things.end()) : things.begin()))
		return {};
	else
		advance(it, isForward ? 1 : -1);
	at = it->name;
	isKeptLast = false;
	said.chosen = last.chosen = it->text;
	return it->text;
}



const Read::Thing *Reader::At(const Read &now) const
{
	const auto it = ranges::find(now.Things(), at, &Read::Thing::name);
	return it == now.Things().end() ? nullptr : &*it;
}



string Reader::Value(const Read &now, bool isForward)
{
	const auto it = Kept(now.values);
	const auto end = now.values.end();
	if(isForward)
	{
		const auto after = it == end ? now.values.begin() : next(it);
		if(after == end)
			return {};
		kept = *after;
	}
	else if(!kept)
		return {};
	else if(it == end || it == now.values.begin())
	{
		kept.reset();
		return Now(now).chosen;
	}
	else
		kept = *prev(it);
	isKeptLast = true;
	return kept->text;
}



const Picture::Place *Reader::Place(const Read &now) const
{
	const auto it = Kept(now.values);
	if(isKeptLast && it != now.values.end())
		return &it->place;
	const Read::Thing *thing = At(now);
	return !now.row.empty() ? &now.place : thing ? &thing->place : nullptr;
}



Reader::State Reader::Now(const Read &now) const
{
	const Read::Thing *thing = At(now);
	return {now.page, now.title, !now.row.empty() || !thing ? now.row : thing->text, now.thing, now.button};
}



vector<Read::Value>::const_iterator Reader::Kept(const vector<Read::Value> &among) const
{
	return ranges::find_if(among, [this](const Read::Value &value) { return kept && IsSame(*kept, value); });
}



string Reader::Other(const Read &now)
{
	if(!kept || now.row.empty())
		return Now(now).chosen;
	const auto it = Kept(now.values);
	if(it == now.values.end())
		return now.thing;
	// What stands outside the row and is still the same tells nothing about it.
	const auto before = Kept(values);
	if(!it->isInRow && before != values.end() && it->text == before->text)
		return now.row;
	isKeptLast = true;
	return Read::Together({now.thing, it->text});
}
