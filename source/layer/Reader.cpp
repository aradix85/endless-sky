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
	bool Has(const vector<Picture::Text> &texts, const Picture::Text &place)
	{
		return ranges::any_of(texts, [&place](const Picture::Text &text) {
			return text.x == place.x && text.y == place.y; });
	}

	// What has come where nothing stood, while everything else is still in its place: the game tells something.
	string Appeared(const vector<Picture::Text> &before, const vector<Picture::Text> &now)
	{
		if(now.size() <= before.size()
				|| !ranges::all_of(before, [&now](const Picture::Text &text) { return Has(now, text); }))
			return {};
		vector<string> texts;
		for(const Picture::Text &text : now)
			if(!Has(before, text))
				texts.push_back(text.text);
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
	if(!parts.empty() || state.chosen != said.chosen)
		parts.push_back(state.chosen);
	if(!isNew && state.button != said.button)
		parts.push_back(state.button);
	if(!isNew && state.page == said.page && state.title == said.title)
		parts.push_back(Appeared(around, now.around));
	said = state;
	around = now.around;
	isNew = false;
	return Read::Sentences(parts);
}



string Reader::Where(const Read &now) const
{
	vector<string> parts = {name, now.page, now.title};
	parts.insert(parts.end(), now.columns.begin(), now.columns.end());
	parts.push_back(Now(now).chosen);
	parts.push_back(now.prose);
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
	said.chosen = last.chosen = it->text;
	return it->text;
}



const Read::Thing *Reader::At(const Read &now) const
{
	const auto it = ranges::find(now.Things(), at, &Read::Thing::name);
	return it == now.Things().end() ? nullptr : &*it;
}



Reader::State Reader::Now(const Read &now) const
{
	const Read::Thing *thing = At(now);
	return {now.page, now.title, !now.row.empty() || !thing ? now.row : thing->text, now.button};
}
