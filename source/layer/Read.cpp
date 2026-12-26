/* Read.cpp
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

#include "Read.h"

#include "Listing.h"
#include "Loose.h"
#include "Tiles.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <ranges>
#include <utility>

using namespace std;

namespace {
	// It stands to the left of the field, if there is one.
	const Picture::Text *LabelOf(const Picture &picture, const Picture::Area &field)
	{
		const Picture::Text *found = nullptr;
		for(const Picture::Text &text : picture.texts)
			if(text.IsLabel() && field.SpansY(text.y) && text.x < field.x && (!found || text.x > found->x))
				found = &text;
		return found;
	}

	void Add(vector<Read::Value> &values, const string &name, bool isInRow, const string &text,
		const Picture::Place &place)
	{
		const auto number = ranges::count_if(values, [&name, isInRow](const Read::Value &value) {
			return value.name == name && value.isInRow == isInRow; });
		if(!text.empty())
			values.push_back({name, static_cast<size_t>(number), isInRow, text, place});
	}

	// What the colour of a text or behind it means, in words. It is said with the first text that has it or stands on it,
	// but for a label: behind the whole row it is about its name, behind one value about that.
	string Meaning(const Picture &picture, const vector<Picture::Text> &row, const Picture::Text &text,
		const Wording::Words &words)
	{
		vector<string> meanings;
		for(const Picture::Area &area : picture.areas)
		{
			const auto first = ranges::find_if(row, [&area](const Picture::Text &it) {
				return !it.IsLabel() && area.SpansX(it.x) && area.SpansY(it.y); });
			if(first != row.end() && first->x == text.x)
				meanings.push_back(words("color: " + area.color, {}));
		}
		if(text.color && ranges::find(row, text.color, &Picture::Text::color)->x == text.x)
			meanings.push_back(words("color: " + *text.color, {}));
		return Wording::Together(meanings);
	}

	// The texts of a row, and in words what its pictures and colours mean. Before a number that stands bare comes the
	// name of its column.
	vector<Read::Value> Row(const Listing &listing, const Wording::Words &words)
	{
		const vector<Picture::Text> &columns = listing.heading.columns;
		auto rows = listing.texts;
		// Where columns have names a row is one line; what else its area lies behind is not of that row.
		if(!columns.empty())
			rows.resize(1);
		vector<Read::Value> values;
		for(const vector<Picture::Text> &row : rows)
		{
			string label;
			for(const Picture::Text &text : row)
			{
				if(listing.IsUse(text))
					continue;
				string part = Wording::Named(Wording::Plain(text.text), words);
				const bool isName = values.empty() || columns.empty();
				const string column = isName ? string() : Wording::Plain(Listing::Nearest(columns, text).text);
				if(!isName && Wording::IsNumber(part))
					part.insert(0, column + ' ');
				if(text.IsLabel() && &text != &row.back())
					label = part;
				else
					Add(values, column, true,
						Wording::Together({exchange(label, {}), part, Meaning(listing.picture, row, text, words)}), {text.x, text.y});
			}
		}
		const Picture::Area &width = *listing.width;
		for(const Picture::Sprite &sprite : listing.picture.sprites)
			if(listing.chosen->SpansY(sprite.MiddleY()) && sprite.x <= width.x + width.width
					&& sprite.x + sprite.width >= width.x)
				Add(values, {}, true, words("picture: " + sprite.name, {{"<number>", to_string(sprite.number)}}), sprite);
		return values;
	}

	// The name of a bar stands over it.
	const Picture::Text *NameOver(const Picture &picture, const Picture::Bar &bar)
	{
		const Picture::Text *found = nullptr;
		for(const Picture::Text &text : picture.texts)
			if(!text.text.empty() && text.y < bar.y && bar.SpansX(text.x) && (!found || text.y >= found->y))
				found = &text;
		return found;
	}

	// What is said in another way than as a value: what the arrows reach with the titles over it, the names of the bars,
	// what Enter does where there is no list, and a field with its label.
	vector<Picture::Place> Said(const Listing &listing)
	{
		vector<Picture::Place> said = listing.Reached();
		for(const Picture::Bar &bar : listing.picture.bars)
			if(const Picture::Text *name = NameOver(listing.picture, bar))
				said.push_back({name->x, name->y, 1., 1.});
		if(!listing.line)
			for(const Picture::Text &use : listing.uses)
				said.push_back({use.x, use.y, 1., 1.});
		if(listing.field)
			said.push_back(*listing.field);
		if(const Picture::Text *label = listing.field ? LabelOf(listing.picture, *listing.field) : nullptr)
			said.push_back({label->x, label->y, 1., 1.});
		return said;
	}

	// Some have none on the screen, and those get one from us.
	Read::Thing Bar(const Picture &picture, const Picture::Bar &bar, const Wording::Words &words)
	{
		const Picture::Text *over = NameOver(picture, bar);
		const string name = over ? Wording::Plain(over->text) : words("bar: " + bar.name, {});
		const string percent = to_string(lround(bar.value * 100.));
		const Picture::Place &place = bar;
		return {bar.name, words("layer: bar", {{"<name>", name}, {"<percent>", percent}}), '\0', true, bar.value, place};
	}

	// Whether it is on, if a checkbox stands right before its label.
	string StateOf(const Picture &picture, const Picture::Button &button, const Wording::Words &words)
	{
		const auto box = ranges::find_if(picture.sprites, [&button](const Picture::Sprite &sprite) {
			return abs(sprite.x + sprite.width - button.x) <= 1. && sprite.SpansY(button.y); });
		return box == picture.sprites.end() ? string() : words("picture: " + box->name, {});
	}

	Read::Thing Button(const Picture &picture, const Picture::Button &button, const Wording::Words &words)
	{
		const string label = Wording::Plain(button.label);
		const string name = words("button: " + label, {});
		vector<string> parts = {name.empty() ? label : name, StateOf(picture, button, words)};
		const auto letter = static_cast<unsigned char>(button.key);
		const string key(letter ? 1 : 0, static_cast<char>(toupper(letter)));
		parts.push_back(isupper(letter) ? words("layer: shift", {{"<key>", key}}) : Wording::Named(key, words));
		if(!button.isActive)
			parts.push_back(words("layer: unavailable", {}));
		const Picture::Place &place = button;
		return {letter ? string(1, button.key) : button.label, Wording::Together(parts), button.key, button.isActive, 0.,
			place};
	}
}



Read::Read(const Picture &picture, const Wording::Words &words, const vector<const Picture *> &under)
{
	Tiles tiles(picture, words);
	const Picture &main = tiles.list;
	const Listing listing(main, words);
	AddList(listing, words);
	if(tiles.isTold)
		list = picture.ChosenList()->name;
	if(!tiles.over.empty())
	{
		title = Wording::Plain(tiles.over.front().text);
		if(tiles.over.size() > 1)
			count = tiles.over.back().text;
	}
	AddOthers(picture, words);
	if(listing.chosen)
		values = Row(listing, words);
	AddCount(main, words);
	if(tiles.isTold && !values.empty())
		tiles.AddIcons(values.front().text, values.front().place, picture, *listing.chosen, words);
	if(listing.field)
		AddField(main, *listing.field, words);
	else
		AddRow(listing, words);
	// Over it stands its name again.
	const auto top = ranges::min_element(tiles.about.texts, {}, &Picture::Text::y);
	if(top != tiles.about.texts.end() && Wording::Plain(top->text) == thing)
		tiles.about.texts.erase(top);
	AddLoose(tiles.about, {}, words);
	for(Value &value : values)
		value.isOfRow = !value.isInRow;
	const Picture &rest = tiles.isTold ? tiles.rest : main;
	AddLoose(rest, tiles.isTold ? Said(Listing(rest, words)) : Said(listing), words);
	MarkAbout(listing.chosen);
	for(const Picture::Sprite &ship : picture.outlines)
		AddShip(ship, words);
	AddThings(picture, words);
	for(const Picture *it : under)
		AddUnder(*it, words);
}



void Read::AddToRow(const string &text)
{
	row = Wording::Together({row, text});
	values.insert(values.begin(), {text, 0, true, text, place});
}



void Read::Compare(const string &name, const Picture &other, const Wording::Words &words)
{
	// Without its label, for that stands before the value of what is chosen.
	const auto Bare = [](const Loose &loose) { return Wording::Bare(loose.text.substr(loose.text.find(':') + 1)); };
	vector<Loose> theirs = Loose::In(other, {}, words);
	// A label over other labels has nothing to compare.
	erase_if(theirs, [&Bare](const Loose &loose) { return Bare(loose).empty(); });
	for(Value &value : values | views::filter(&Value::isOfRow))
	{
		const auto it = ranges::find(theirs, value.name, &Loose::name);
		if(value.name.empty() || it == theirs.end())
			continue;
		value.text = words("layer: beside", {{"<value>", value.text}, {"<name>", name}, {"<other>", Bare(*it)}});
		theirs.erase(it);
	}
	const auto end = ranges::find_if(values | views::reverse, [](const Value &value) {
		return value.isInRow || value.isOfRow; }).base();
	vector<Value> alone;
	for(const Loose &loose : theirs)
	{
		alone.push_back({name + loose.name, 0, false, words("layer: value", {{"<name>", name}, {"<value>", loose.text}})});
		alone.back().isOfRow = true;
		// The pointer would find that of another value there.
		alone.back().place = loose.place;
	}
	values.insert(end, alone.begin(), alone.end());
}



span<const Read::Thing> Read::Things() const
{
	if(!button.empty())
		return {};
	return bars.empty() ? buttons : bars;
}



void Read::AddList(const Listing &listing, const Wording::Words &words)
{
	const Picture::List *list = listing.picture.ChosenList();
	title = list ? words("list: " + list->name, {}) : listing.heading.title;
	isList = list || listing.chosen || (listing.line && !listing.uses.empty());
	for(const Picture::Text &use : listing.uses)
		if(listing.chosen ? listing.chosen->SpansY(use.y) : !listing.line)
			uses.push_back(listing.UseOf(use));
	// The game does the first of them with Enter.
	if(!uses.empty())
		uses.front() = words("layer: enter", {{"<use>", uses.front()}});
	// Every answer is something to do.
	if(listing.chosen && !listing.line)
		for(const vector<Picture::Text> &answer : listing.Numbered())
			if(!listing.chosen->SpansY(answer.front().y))
				uses.push_back(Wording::Named(
					Wording::Together({Wording::Plain(answer.front().text), Wording::Plain(answer.back().text)}), words));
	for(const Picture::Text &column : listing.heading.columns)
		if(ranges::find(listing.uses, column.x, &Picture::Text::x) == listing.uses.end())
			columns.push_back(Wording::Plain(column.text));
}



void Read::AddOthers(const Picture &picture, const Wording::Words &words)
{
	for(const Picture::List &list : picture.lists)
	{
		if(list.isChosen)
			continue;
		others.push_back(words("layer: other list", {{"<list>", words("list: " + list.name, {})}}));
		// As it would be with the keys in that one.
		Picture other = picture;
		for(Picture::List &it : other.lists)
			it.isChosen = it.name == list.name;
		const Tiles tiles(other, words);
		if(!tiles.isTold)
			continue;
		const Listing listing(tiles.list, words);
		if(vector<Value> there = listing.chosen ? Row(listing, words) : vector<Value>(); !there.empty())
		{
			tiles.AddIcons(there.front().text, there.front().place, picture, *listing.chosen, words);
			aside.push_back(there.front());
			aside.back().name = there.front().text;
			for(const Value &value : there | views::drop(1))
				aside.back().text = Wording::Together({aside.back().text, value.text});
			others.back() = Wording::Together({others.back(), aside.back().text});
		}
		else
		{
			const string none = words("layer: none", {});
			aside.push_back({{}, 0, false, Wording::Together({words("list: " + list.name, {}), none})});
			others.back() = Wording::Together({others.back(), none});
		}
	}
}



void Read::AddCount(const Picture &picture, const Wording::Words &words)
{
	const Picture::List *from = picture.ChosenList();
	if(!from || !from->count.rows)
		return;
	// A heading over some of the rows is not about all of them.
	if(!title.empty() && title == words("list: " + from->name, {}))
		count = to_string(from->count.rows);
	if(from->count.number)
		position = words("layer: position",
			{{"<number>", to_string(from->count.number)}, {"<count>", to_string(from->count.rows)}});
	if(from->count.chosen > 1 && !values.empty())
		values.front().text = Wording::Together({values.front().text, words("layer: several",
			{{"<number>", to_string(from->count.chosen)}, {"<state>", words("layer: chosen", {})}})});
}



void Read::AddLoose(const Picture &picture, const vector<Picture::Place> &said, const Wording::Words &words)
{
	for(const Loose &loose : Loose::In(picture, said, words))
		Add(values, loose.name, false, loose.text, loose.place);
}



void Read::AddRow(const Listing &listing, const Wording::Words &words)
{
	if(!values.empty())
	{
		vector<string> parts(values.size());
		ranges::transform(values, parts.begin(), &Value::text);
		row = Wording::Together(parts);
		thing = parts.front();
		place = values.front().place;
		values.erase(values.begin());
	}
	else if(isList)
		row = words("layer: none", {});
	else if(!uses.empty())
	{
		row = thing = exchange(uses, {}).front();
		place = {listing.uses.front().x, listing.uses.front().y};
	}
}



void Read::AddField(const Picture &picture, const Picture::Area &field, const Wording::Words &words)
{
	const auto typed = ranges::find_if(picture.texts, [&field](const Picture::Text &text) {
		return field.SpansX(text.x) && field.SpansY(text.y); });
	input = typed == picture.texts.end() ? string() : typed->text;
	if(!input->empty())
	{
		const string last(1, input->back());
		sign = isupper(static_cast<unsigned char>(last.front())) ? words("layer: capital", {{"<letter>", last}})
			: last == " " ? words("layer: space", {}) : Wording::Named(last, words);
	}
	const Picture::Text *label = LabelOf(picture, field);
	thing = label ? Wording::Plain(label->text) : words("layer: field", {});
	row = Wording::Together({thing, input->empty() ? words("layer: empty", {}) : Wording::Named(*input, words)});
	const Picture::Place &spot = field;
	place = spot;
}



void Read::AddShip(const Picture::Sprite &ship, const Wording::Words &words)
{
	const size_t count = values.size();
	Add(values, {}, false, words("layer: picture", {{"<shown>", ship.name}}), ship);
	if(values.size() == count)
		return;
	// It comes after the first of those that stand under it, for with that one the values begin.
	const auto last = prev(values.end());
	const auto under = find_if(values.begin(), last, [&ship](const Value &value) {
		return !value.isInRow && value.place.y > ship.y + ship.height; });
	if(under != last)
		rotate(next(under), last, values.end());
}



void Read::MarkAbout(const Picture::Area *chosen)
{
	// Where the game tells what is about the chosen row, nothing is about the screen.
	if(!title.empty() || !columns.empty() || !list.empty())
		return;
	auto loose = values | views::filter([](const Value &value) { return !value.isInRow; });
	if(loose.empty())
		return;
	// Over a list all that stands in its column. Elsewhere the first text, and if that has no label what goes on under it.
	const Value &first = loose.front();
	const auto IsPart = [&first, chosen](const Value &value) {
		if(chosen)
			return chosen->SpansX(value.place.x) && value.place.y < chosen->y;
		return &value == &first || (first.name.empty() && value.name.empty() && value.place.x == first.place.x);
	};
	for(Value &value : loose)
		value.isAbout = IsPart(value);
}



void Read::AddThings(const Picture &picture, const Wording::Words &words)
{
	for(const Picture::Bar &bar : picture.bars)
	{
		bars.push_back(Bar(picture, bar, words));
		// Beside a list of the game the arrows do not come there.
		if(isList)
			Add(values, bar.name, false, bars.back().text, bar);
	}
	for(const Picture::Button &it : picture.buttons)
	{
		if(it.label.empty())
			continue;
		// The page that the player is on is nothing to go to.
		if(it.isChosen && it.key)
		{
			page = Wording::Plain(it.label);
			continue;
		}
		buttons.push_back(Button(picture, it, words));
		if(it.isChosen)
		{
			button = buttons.back().text;
			buttons.back().text = Wording::Together({button, words("layer: chosen", {})});
		}
		if(isList && it.key)
		{
			Add(values, buttons.back().name, false, buttons.back().text, it);
			// A checkbox tells something by itself.
			values.back().isButton = StateOf(picture, it, words).empty();
		}
	}
	isText = !isList && bars.empty() && buttons.empty();
}



void Read::AddUnder(Picture picture, const Wording::Words &words)
{
	const size_t before = values.size();
	AddLoose(picture, {}, words);
	for(Value &value : values | views::drop(before))
		value.isUnder = true;
	// The first screen that has the key gets it. A button without a label is the way back.
	for(Picture::Button &it : picture.buttons)
	{
		if(it.label.empty())
			it.label = words("layer: back", {});
		if(ranges::find(buttons, it.key, &Thing::key) == buttons.end())
			buttons.push_back(Button(picture, it, words));
	}
}
