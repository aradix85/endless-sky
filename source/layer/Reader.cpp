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
#include <functional>
#include <iterator>
#include <utility>

using namespace std;

namespace {
	bool IsSame(const Read::Value &a, const Read::Value &b)
	{
		return a.isInRow == b.isInRow && a.name == b.name && a.number == b.number;
	}

	// Which of these are not among those that were seen, in the row or outside it.
	vector<Read::Value> New(const vector<Read::Value> &seen, const vector<Read::Value> &values, bool isInRow)
	{
		vector<Read::Value> found;
		ranges::copy_if(values, back_inserter(found), [&seen, isInRow](const Read::Value &value) {
			return value.isInRow == isInRow && ranges::none_of(seen, [&value](const Read::Value &it) {
				return it.isInRow == value.isInRow && it.text == value.text; }); });
		return found;
	}

	vector<string> Texts(const vector<Read::Value> &values)
	{
		vector<string> texts(values.size());
		ranges::transform(values, texts.begin(), &Read::Value::text);
		return texts;
	}

	// What comes up by itself beside the row, if nothing went away for it. What lies under the screen tells its news
	// in another way.
	string Appeared(const vector<Read::Value> &before, const vector<Read::Value> &now)
	{
		const auto IsHere = [](const Read::Value &value) { return !value.isUnder; };
		if(ranges::any_of(New(now, before, false), IsHere))
			return {};
		vector<Read::Value> values = New(before, now, false);
		erase_if(values, not_fn(IsHere));
		return Read::Sentences(Texts(values));
	}
}



void Reader::Open(const string &screen)
{
	name = screen;
	isNew = true;
	asked.reset();
	wait = 2;
}



void Reader::Ask(const string &refusal)
{
	asked = refusal;
	wait = 2;
	isMoved = false;
}



void Reader::Move()
{
	isMoved = true;
}



string Reader::Step(const Read &now)
{
	// Another page, or a list of the game: then ours begins anew. Under the title of a list that is empty nothing is said
	// that is not in it.
	if(now.isList || now.page != last.page || now.title != last.title)
		at.clear();
	if(now.page != last.page)
		kept.reset();
	if(!now.isList && !now.isText && now.title.empty() && !At(now) && !now.Things().empty())
		at = now.Things().front().name;
	// On the first picture of another page the game may not have chosen a row yet, so only what stands there twice counts.
	const State state = Now(now);
	const bool isSteady = exchange(last, state) == state;
	if(wait || !isSteady)
	{
		wait = max(0, wait - 1);
		return {};
	}

	string text = News(now, state);
	if(text.empty() && asked)
		text = *asked;
	said = state;
	height = now.place.y;
	values = now.values;
	isNew = false;
	asked.reset();
	return text;
}



string Reader::Where(const Read &now)
{
	isKeptLast = false;
	const string chosen = Now(now).chosen;
	vector<string> parts = {name, now.page, now.title};
	parts.insert(parts.end(), now.columns.begin(), now.columns.end());
	parts.push_back(chosen);
	parts.insert(parts.end(), now.uses.begin(), now.uses.end());
	parts.insert(parts.end(), now.others.begin(), now.others.end());
	for(const Read::Thing &button : now.buttons)
		if(button.text != chosen)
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
	return !now.thing.empty() ? &now.place : thing ? &thing->place : nullptr;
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



string Reader::News(const Read &now, const State &state)
{
	vector<string> parts;
	if(isNew)
		parts.push_back(name);
	if(isNew || state.page != said.page)
		parts.push_back(state.page);
	if(isNew || state.title != said.title)
		parts.push_back(state.title);
	// What the screen is about, such as the description of a planet: once, when the player comes there.
	if(isNew && values.empty() && !now.isText)
		parts.push_back(now.about);
	const bool isOther = !isNew && (state.thing != said.thing
		|| (isMoved && (state.chosen != said.chosen || now.place.y != height)));
	if(isOther)
		isMoved = false;
	if(!parts.empty() || isOther || state.chosen != said.chosen)
	{
		isKeptLast = false;
		parts.push_back(isOther ? Other(now) : asked && parts.empty() ? Changed(now) : state.chosen);
	}
	if(!isNew && state.button != said.button)
		parts.push_back(state.button);
	parts.push_back(Beside(now, isOther, state.page == said.page && state.title == said.title));
	return Read::Sentences(parts);
}



string Reader::Other(const Read &now)
{
	if(!kept || now.thing.empty())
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



string Reader::Changed(const Read &now) const
{
	const vector<Read::Value> fresh = New(values, now.values, true);
	// What went away can only be heard from the whole.
	const bool isLess = ranges::any_of(values, [&now](const Read::Value &value) {
		return value.isInRow && ranges::none_of(now.values, [&value](const Read::Value &it) {
			return IsSame(it, value); }); });
	if(fresh.empty() || isLess)
		return Now(now).chosen;
	vector<string> parts = Texts(fresh);
	parts.insert(parts.begin(), now.thing);
	return Read::Together(parts);
}



string Reader::Beside(const Read &now, bool isOther, bool isSamePage)
{
	// What comes with another row, page or title belongs to that. What a key has changed is said, and so is what has
	// changed while another screen lay over this one.
	string text;
	if(isSamePage && (asked || (isNew && !values.empty())))
		text = Read::Sentences(Texts(New(values, now.values, false)));
	else if(isSamePage && !isNew && !isOther)
		text = Appeared(values, now.values);
	if(!isNew || !now.isText || now.values.empty() || !text.empty())
		return text;
	// Where nothing can be chosen the texts are what the player came for.
	const auto it = Kept(now.values);
	kept = it == now.values.end() ? now.values.front() : *it;
	isKeptLast = true;
	return kept->text;
}
