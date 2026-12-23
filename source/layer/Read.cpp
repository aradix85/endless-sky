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

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <map>
#include <ranges>
#include <set>
#include <utility>

using namespace std;

namespace {
	// A heading stands on a line, and the list under it is as wide as that line.
	bool IsLine(const Picture::Area &area)
	{
		return area.height == 1. && area.width > 1.;
	}

	bool IsLabel(const Picture::Text &text)
	{
		return text.text.ends_with(':');
	}

	// What a click does with a row stands in that row, between square brackets.
	bool IsUse(const Picture::Text &text)
	{
		return text.text.size() > 2 && text.text.starts_with('[') && text.text.ends_with(']');
	}

	// Between the left and the right side. The font rounds the place of a text, the rest is not rounded.
	bool IsWithin(const Picture::Place &place, double x)
	{
		return x >= place.x - 1. && x <= place.x + place.width;
	}

	bool IsBeside(const Picture::Place &place, double y)
	{
		return y >= place.y && y < place.y + place.height;
	}

	double Middle(const Picture::Place &place)
	{
		return place.y + place.height / 2.;
	}

	// The line over the list in which this place is, or none. It is the last one over it; and if there is only one under
	// it, that one, for a row that is still scrolling into sight comes from behind it.
	const Picture::Area *LineOver(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
			if(IsLine(area) && IsWithin(area, place.x)
					&& (!found || pair(area.y < place.y, area.y) > pair(found->y < place.y, found->y)))
				found = &area;
		return found;
	}

	// What is as wide as the list in which this place is.
	const Picture::Area *Width(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area *line = LineOver(picture, place);
		return line ? line : &place;
	}

	// The rows of those texts for which this is so.
	template<class Is>
	vector<vector<Picture::Text>> RowsOf(const Picture &picture, const Is &is)
	{
		vector<Picture::Text> texts;
		ranges::copy_if(picture.texts, back_inserter(texts), [&is](const Picture::Text &text) {
			return !text.text.empty() && is(text); });
		return Read::Rows(std::move(texts));
	}

	vector<vector<Picture::Text>> RowsAt(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area &width = *Width(picture, place);
		return RowsOf(picture, [&place, &width](const Picture::Text &text) {
			return IsWithin(width, text.x) && IsBeside(place, text.y); });
	}

	// The one that the arrows go through, or nothing where the game does not say so.
	const Picture::List *ListOf(const Picture &picture)
	{
		const auto it = ranges::find(picture.lists, true, &Picture::List::isChosen);
		return it == picture.lists.end() ? nullptr : &*it;
	}

	// The chosen row of a list has an area behind it. What lies behind a whole list is larger, and what only marks a
	// value does not begin where its row does.
	const Picture::Area *Chosen(const Picture &picture)
	{
		const Picture::List *list = ListOf(picture);
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
		{
			if(list && !(IsWithin(*list, area.x) && IsBeside(*list, Middle(area))))
				continue;
			const auto rows = RowsAt(picture, area);
			if(!rows.empty() && !IsLine(area) && IsWithin(area, rows.front().front().x)
					&& (!found || area.width * area.height < found->width * found->height))
				found = &area;
		}
		return found;
	}

	// The last row of texts over a line. A list that has scrolled goes on behind it, out of sight.
	vector<Picture::Text> Over(const Picture &picture, const Picture::Area &line)
	{
		const auto rows = RowsOf(picture, [&line](const Picture::Text &text) {
			return IsWithin(line, text.x) && text.y < line.y && text.isInSight; });
		return rows.empty() ? vector<Picture::Text>() : rows.back();
	}

	vector<vector<Picture::Text>> Under(const Picture &picture, const Picture::Area &line)
	{
		return RowsOf(picture, [&line](const Picture::Text &text) { return IsWithin(line, text.x) && text.y > line.y; });
	}

	const Picture::Text &Nearest(const vector<Picture::Text> &names, const Picture::Text &text)
	{
		return *ranges::min_element(names, {}, [&text](const Picture::Text &name) { return abs(name.x - text.x); });
	}

	// What stands over a line: the title of the list under it, and the names of the columns.
	struct Heading {
		string title;
		vector<Picture::Text> columns;
	};

	Heading HeadingOf(const Picture &picture, const Picture::Area *line)
	{
		Heading heading;
		if(line)
			heading.columns = Over(picture, *line);
		// Beside a title stands the name of one column at most; where there are more the first is one as well.
		if(!heading.columns.empty() && heading.columns.size() <= 2)
		{
			heading.title = Read::Plain(heading.columns.front().text);
			// What stands behind a label is its value.
			if(IsLabel(heading.columns.front()))
				heading.columns.clear();
			else
				heading.columns.erase(heading.columns.begin());
		}
		return heading;
	}

	// Everything that a click can do with a row of the list under this line.
	vector<Picture::Text> Uses(const Picture &picture, const Picture::Area *line)
	{
		vector<Picture::Text> uses;
		if(line)
			ranges::copy_if(picture.texts, back_inserter(uses), [line](const Picture::Text &text) {
				return IsUse(text) && IsWithin(*line, text.x) && text.y > line->y; });
		return uses;
	}

	// Over it may stand how many at once.
	string UseOf(const Picture::Text &use, const vector<Picture::Text> &columns)
	{
		const string name = use.text.substr(1, use.text.size() - 2);
		const auto over = ranges::find(columns, use.x, &Picture::Text::x);
		return over == columns.end() ? name : name + ' ' + over->text;
	}

	// The rows of a list, from this one up and down: each stands as far from the next as the chosen one is high.
	void AddRows(vector<Picture::Place> &rows, const Picture &picture, const Picture::Area &width, double y, double step)
	{
		const auto IsRow = [&picture, &width](double at) {
			return ranges::any_of(picture.texts, [&width, at](const Picture::Text &text) {
				return IsWithin(width, text.x) && abs(text.y - at) < .5; });
		};
		for(const double next : {-step, step})
		{
			double at = y;
			while(IsRow(at))
			{
				rows.push_back({width.x, at - .5, width.width, 1.});
				at += next;
			}
		}
	}

	// Where a click can do something with the rows, the arrows go through those that say so, and through those that have
	// a text in each column in which all of these have one: a good that is not for sale here.
	void AddUsable(vector<Picture::Place> &rows, const Picture &picture, const Picture::Area &line)
	{
		const auto list = Under(picture, line);
		map<string, set<double>> columns;
		for(const vector<Picture::Text> &row : list)
		{
			set<double> here;
			for(const Picture::Text &text : row)
				if(!IsUse(text))
					here.insert(text.x);
			for(const Picture::Text &use : row | views::filter(IsUse))
				erase_if(columns.try_emplace(use.text, here).first->second, [&here](double x) { return !here.contains(x); });
		}
		for(const vector<Picture::Text> &row : list)
			if(ranges::any_of(row, IsUse) || ranges::any_of(columns | views::values, [&row](const set<double> &all) {
					return all.size() > 1 && ranges::all_of(all, [&row](double x) {
						return ranges::find(row, x, &Picture::Text::x) != row.end(); }); }))
				rows.push_back({line.x, row.front().y, line.width, 1.});
	}

	// What the arrows go through, and the titles over it. The lists that stand beside the one with the chosen row, or on
	// from it, are under a line just as long; without one only the first list has its title said.
	vector<Picture::Place> Reached(const Picture &picture, const Picture::Area *chosen, const Picture::Area *line,
		bool hasUses)
	{
		vector<Picture::Place> rows(picture.lists.begin(), picture.lists.end());
		const double step = chosen ? ceil(chosen->height) : 0.;
		if(hasUses)
			AddUsable(rows, picture, *line);
		if(chosen && !line)
			AddRows(rows, picture, *chosen, RowsAt(picture, *chosen).front().front().y, step);
		for(const Picture::Area &area : picture.areas)
			if(line && IsLine(area) && area.width == line->width && (chosen || &area == line))
			{
				for(const Picture::Text &title : Over(picture, area))
					rows.push_back({area.x, title.y, area.width, 1.});
				const auto under = Under(picture, area);
				if(chosen && !hasUses && !under.empty())
					AddRows(rows, picture, area, under.front().front().y, step);
			}
		return rows;
	}

	// The game shortens a large one, with a letter at the end: 74.746M.
	bool IsNumber(const string &text)
	{
		return ranges::any_of(text, [](unsigned char c) { return isdigit(c); })
			&& none_of(text.begin(), prev(text.end()), [](unsigned char c) { return isalpha(c) || isspace(c); });
	}

	string Sign(const string &sign, const Read::Words &words)
	{
		const string name = words("sign" + sign, {});
		return name.empty() ? sign : name;
	}

	void Add(vector<Read::Value> &values, const string &name, bool isInRow, const string &text,
		const Picture::Place &place)
	{
		const auto number = ranges::count_if(values, [&name, isInRow](const Read::Value &value) {
			return value.name == name && value.isInRow == isInRow; });
		if(!text.empty())
			values.push_back({name, static_cast<size_t>(number), isInRow, text, place});
	}

	// What the colour behind a text means, in words. It is said with the first text that stands on it: behind the whole
	// row it is about its name, behind one value about that.
	string Meaning(const Picture &picture, const vector<Picture::Text> &row, const Picture::Text &text,
		const Read::Words &words)
	{
		vector<string> meanings;
		for(const Picture::Area &area : picture.areas)
		{
			const auto first = ranges::find_if(row, [&area](const Picture::Text &it) {
				return IsWithin(area, it.x) && IsBeside(area, it.y); });
			if(first != row.end() && first->x == text.x)
				meanings.push_back(words("color: " + area.color, {}));
		}
		return Read::Together(meanings);
	}

	// The texts of a row, and in words what its pictures and colours mean. Before a number that stands bare comes the
	// name of its column.
	vector<Read::Value> Row(const Picture &picture, const Picture::Area &chosen, const vector<Picture::Text> &columns,
		const Read::Words &words)
	{
		const Picture::Area &width = *Width(picture, chosen);
		auto rows = RowsAt(picture, chosen);
		// In a table a row is one line; what else its area lies behind is not of that row.
		if(!columns.empty())
			rows.resize(1);
		vector<Read::Value> values;
		for(const vector<Picture::Text> &row : rows)
			for(const Picture::Text &text : row)
			{
				if(IsUse(text))
					continue;
				string part = Read::Named(Read::Plain(text.text), words);
				const bool isName = values.empty() || columns.empty();
				const string column = isName ? string() : Read::Plain(Nearest(columns, text).text);
				if(!isName && IsNumber(part))
					part.insert(0, column + ' ');
				Add(values, column, true, Read::Together({part, Meaning(picture, row, text, words)}), {text.x, text.y});
			}
		for(const Picture::Sprite &sprite : picture.sprites)
			if(IsBeside(chosen, Middle(sprite)) && sprite.x <= width.x + width.width && sprite.x + sprite.width >= width.x)
				Add(values, {}, true, words("picture: " + sprite.name, {}), sprite);
		return values;
	}

	// The name of a bar stands over it.
	const Picture::Text *NameOver(const Picture &picture, const Picture::Bar &bar)
	{
		const Picture::Text *found = nullptr;
		for(const Picture::Text &text : picture.texts)
			if(!text.text.empty() && text.y < bar.y && IsWithin(bar, text.x) && (!found || text.y >= found->y))
				found = &text;
		return found;
	}

	// Some have none on the screen, and those get one from us.
	Read::Thing Bar(const Picture &picture, const Picture::Bar &bar, const Read::Words &words)
	{
		const Picture::Text *over = NameOver(picture, bar);
		const string name = over ? Read::Plain(over->text) : words("bar: " + bar.name, {});
		const string percent = to_string(lround(bar.value * 100.));
		const Picture::Place &place = bar;
		return {bar.name, words("layer: bar", {{"<name>", name}, {"<percent>", percent}}), '\0', true, bar.value, place};
	}

	Read::Thing Button(const Picture::Button &button, const Read::Words &words)
	{
		vector<string> parts = {Read::Plain(button.label)};
		const auto letter = static_cast<unsigned char>(button.key);
		const string key(letter ? 1 : 0, static_cast<char>(toupper(letter)));
		parts.push_back(isupper(letter) ? words("layer: shift", {{"<key>", key}}) : key);
		if(!button.isActive)
			parts.push_back(words("layer: unavailable", {}));
		const Picture::Place &place = button;
		return {button.label, Read::Together(parts), button.key, button.isActive, 0., place};
	}

	// What is said in no other way: not in one of these places, or on a button.
	bool IsLoose(const Picture &picture, const vector<Picture::Place> &said, const Picture::Text &text)
	{
		return ranges::none_of(said, [&text](const Picture::Place &place) {
				return IsWithin(place, text.x) && IsBeside(place, text.y); })
			&& ranges::find(picture.buttons, text.text, &Picture::Button::label) == picture.buttons.end();
	}

	bool IsTitle(const Picture &picture, const Picture::Text &text)
	{
		return ranges::any_of(picture.areas, [&picture, &text](const Picture::Area &area) {
			const auto over = IsLine(area) ? Over(picture, area) : vector<Picture::Text>();
			return !over.empty() && over.front().x == text.x && over.front().y == text.y; });
	}

	// Labels with nothing beside them stand over their values: the nearest row under them, if that has one for each.
	void JoinLabels(vector<vector<Picture::Text>> &rows)
	{
		for(auto row = rows.begin(); row != rows.end(); ++row)
		{
			const Picture::Text &label = row->front();
			const auto found = ranges::min_element(next(row), rows.end(), {}, [&label](const vector<Picture::Text> &under) {
				const Picture::Text &text = Nearest(under, label);
				return hypot(text.x - label.x, text.y - label.y); });
			if(!ranges::all_of(*row, IsLabel) || found == rows.end() || found->size() != row->size()
					|| ranges::any_of(*found, IsLabel))
				continue;
			vector<Picture::Text> joined;
			for(size_t i = 0; i < row->size(); ++i)
			{
				joined.push_back((*row)[i]);
				joined.push_back((*found)[i]);
			}
			*row = std::move(joined);
			rows.erase(found);
		}
	}

	// The name of the column that this number stands in, or nothing.
	string ColumnOf(const Picture &picture, const Picture::Text &number)
	{
		const Picture::Area place = {{number.x, number.y}, {}};
		const Picture::Area *line = LineOver(picture, place);
		const vector<Picture::Text> columns = line && line->y < number.y ? HeadingOf(picture, line).columns
			: vector<Picture::Text>();
		return columns.empty() ? string() : Read::Plain(Nearest(columns, number).text) + ' ';
	}

	// The parts of each thing in a row, and where it begins. Two may stand at the same height: each begins at its label.
	vector<pair<Picture::Place, vector<string>>> ThingsIn(const Picture &picture, const vector<Picture::Text> &row,
		const Read::Words &words)
	{
		vector<pair<Picture::Place, vector<string>>> things;
		for(const Picture::Text &text : row)
		{
			const bool isAfterLabel = !things.empty() && things.back().second.back().ends_with(':');
			// A label without its value says nothing.
			if(text.text.empty() && isAfterLabel)
				things.pop_back();
			if(text.text.empty())
				continue;
			string part = Read::Named(Read::Plain(text.text), words);
			if(things.empty() || part.ends_with(':'))
				things.push_back({{text.x, text.y}, {}});
			else if(IsNumber(part) && !isAfterLabel)
				part.insert(0, ColumnOf(picture, text));
			things.back().second.push_back(part);
		}
		return things;
	}

	// All that is loose, from top to bottom. What stands over a line is the title of the first thing under it, and there
	// that begins; and what ends with a comma goes on in the next row.
	void AddLoose(vector<Read::Value> &values, const Picture &picture, const vector<Picture::Place> &said,
		const Read::Words &words)
	{
		string title;
		Picture::Place place;
		vector<Picture::Text> loose;
		ranges::copy_if(picture.texts, back_inserter(loose), [&picture, &said](const Picture::Text &text) {
			return IsLoose(picture, said, text); });
		auto rows = Read::Rows(std::move(loose));
		JoinLabels(rows);
		for(const vector<Picture::Text> &row : rows)
		{
			for(const auto &[start, thing] : ThingsIn(picture, row, words))
			{
				if(title.empty())
					place = start;
				title = Read::Sentences({title, Read::Together(thing)});
				if(!IsTitle(picture, row.front()) && !title.ends_with(','))
					Add(values, thing.front().ends_with(':') ? thing.front() : string(), false, exchange(title, {}),
						place);
			}
		}
		Add(values, {}, false, title, place);
	}
}



vector<vector<Picture::Text>> Read::Rows(vector<Picture::Text> texts)
{
	ranges::stable_sort(texts, {}, [](const Picture::Text &text) { return pair(text.y, text.x); });
	vector<vector<Picture::Text>> rows;
	for(Picture::Text &text : texts)
	{
		if(rows.empty() || rows.back().front().y != text.y)
			rows.emplace_back();
		rows.back().push_back(std::move(text));
	}
	return rows;
}



string Read::Plain(const string &text)
{
	string plain;
	for(size_t i = 0; i < text.size(); ++i)
	{
		const char c = text[i];
		if(c == '\n' && plain.ends_with(' '))
			plain.pop_back();
		if(c == '\n' && !plain.empty() && isalnum(static_cast<unsigned char>(plain.back()))
				&& !islower(static_cast<unsigned char>(text[i + 1])))
			plain += '.';
		if(!isspace(static_cast<unsigned char>(c)))
		{
			if(c != '_')
				plain += c;
		}
		else if(!plain.empty() && plain.back() != ' ')
			plain += ' ';
	}
	if(plain.ends_with(' '))
		plain.pop_back();
	return plain;
}



string Read::Named(string text, const Words &words)
{
	for(size_t start = text.find('"'); start != string::npos; start = text.find('"', start + 1))
		if(start + 2 < text.size() && text[start + 2] == '"')
			text.replace(start + 1, 1, Sign(text.substr(start + 1, 1), words));
	return ranges::any_of(text, [](unsigned char c) { return isalnum(c); }) ? text : Sign(text, words);
}



string Read::Sentences(const vector<string> &parts)
{
	string text;
	for(const string &part : parts)
	{
		const char end = text.empty() ? ' ' : text.back();
		if(!text.empty() && !part.empty())
			text += end == '.' || end == ',' || end == ':' || end == '?' || end == '!' ? " " : ". ";
		text += part;
	}
	return text;
}



string Read::Together(const vector<string> &parts)
{
	string text;
	for(const string &part : parts)
	{
		if(!text.empty() && !part.empty())
			text += text.ends_with(':') ? " " : ", ";
		text += part;
	}
	return text;
}



Read::Read(const Picture &picture, const Words &words, const vector<const Picture *> &under)
{
	const Picture::Area *chosen = Chosen(picture);
	const auto first = ranges::find_if(picture.areas, IsLine);
	const Picture::Area *line = chosen ? LineOver(picture, *chosen) : first == picture.areas.end() ? nullptr : &*first;
	const Heading heading = HeadingOf(picture, line);
	const vector<Picture::Text> found = Uses(picture, line);
	const Picture::List *list = ListOf(picture);
	title = list ? words("list: " + list->name, {}) : heading.title;
	isList = list || chosen || !found.empty();
	for(const Picture::List &it : picture.lists)
		if(!it.isChosen)
			others.push_back(words("layer: other list", {{"<list>", words("list: " + it.name, {})}}));
	for(const Picture::Text &use : found)
		if(chosen && IsBeside(*chosen, use.y))
			uses.push_back(UseOf(use, heading.columns));
	// The game does the first of them with Enter.
	if(!uses.empty())
		uses.front() = words("layer: enter", {{"<use>", uses.front()}});
	for(const Picture::Text &column : heading.columns)
		if(ranges::find(found, column.x, &Picture::Text::x) == found.end())
			columns.push_back(Plain(column.text));
	if(chosen)
		values = Row(picture, *chosen, heading.columns, words);
	if(!values.empty())
	{
		vector<string> parts(values.size());
		ranges::transform(values, parts.begin(), &Value::text);
		row = Together(parts);
		thing = parts.front();
		place = values.front().place;
		values.erase(values.begin());
	}
	else if(isList)
		row = words("layer: none", {});

	vector<Picture::Place> said = Reached(picture, chosen, line, !found.empty());
	for(const Picture::Bar &bar : picture.bars)
		if(const Picture::Text *name = NameOver(picture, bar))
			said.push_back({name->x, name->y, 1., 1.});
	AddLoose(values, picture, said, words);
	if(!isList && title.empty() && columns.empty() && !values.empty())
		about = values.front().text;
	AddThings(picture, words);
	for(const Picture *it : under)
		AddUnder(*it, words);
}



const vector<Read::Thing> &Read::Things() const
{
	return bars.empty() ? buttons : bars;
}



void Read::AddThings(const Picture &picture, const Words &words)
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
		buttons.push_back(Button(it, words));
		if(it.isChosen && it.key)
			page = Plain(it.label);
		else if(it.isChosen)
		{
			button = buttons.back().text;
			buttons.back().text = Together({button, words("layer: chosen", {})});
		}
	}
	isText = !isList && bars.empty() && buttons.empty();
}



void Read::AddUnder(Picture picture, const Words &words)
{
	// What stands there in space is told in another way, and so are the messages.
	erase_if(picture.texts, [](const Picture::Text &text) { return !text.isPlaced; });
	const size_t before = values.size();
	AddLoose(values, picture, {}, words);
	for(Value &value : values | views::drop(before))
		value.isUnder = true;
	// The first screen that has the key gets it. A button without a label is the way back.
	for(Picture::Button &it : picture.buttons)
	{
		if(it.label.empty())
			it.label = words("layer: back", {});
		if(ranges::find(buttons, it.key, &Thing::key) == buttons.end())
			buttons.push_back(Button(it, words));
	}
}
