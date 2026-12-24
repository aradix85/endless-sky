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

	// Where the caret stands: what is typed comes there. A caret is a line that stands upright.
	const Picture::Area *Field(const Picture &picture)
	{
		const auto caret = ranges::find_if(picture.areas, [](const Picture::Area &area) {
			return area.width == 1. && area.height > 1.; });
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
			if(caret != picture.areas.end() && area.width > 1. && IsWithin(area, caret->x) && IsBeside(area, Middle(*caret))
					&& (!found || area.width * area.height < found->width * found->height))
				found = &area;
		return found;
	}

	// It stands to the left of the field, if there is one.
	const Picture::Text *LabelOf(const Picture &picture, const Picture::Area &field)
	{
		const Picture::Text *found = nullptr;
		for(const Picture::Text &text : picture.texts)
			if(IsLabel(text) && IsBeside(field, text.y) && text.x < field.x && (!found || text.x > found->x))
				found = &text;
		return found;
	}

	vector<vector<Picture::Text>> RowsAt(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area &width = *Width(picture, place);
		return RowsOf(picture, [&place, &width](const Picture::Text &text) {
			return IsWithin(width, text.x) && IsBeside(place, text.y); });
	}

	// Also what has scrolled out of sight over it.
	bool IsIn(const Picture::List &list, double x, double y)
	{
		return IsWithin(list, x) && y < list.y + list.height;
	}

	// The one that the arrows go through, or nothing where the game does not say so.
	const Picture::List *ListOf(const Picture &picture)
	{
		const auto it = ranges::find(picture.lists, true, &Picture::List::isChosen);
		return it == picture.lists.end() ? nullptr : &*it;
	}

	// The chosen ones of a list whose rows are tiles.
	vector<Picture::Sprite> Tiles(const Picture &picture, const Picture::List &list, const Read::Words &words)
	{
		vector<Picture::Sprite> tiles;
		ranges::copy_if(picture.sprites, back_inserter(tiles), [&list, &words](const Picture::Sprite &sprite) {
			return sprite.list == list.name && IsIn(list, sprite.x, Middle(sprite))
				&& !words("tile: " + sprite.name, {}).empty(); });
		return tiles;
	}

	// What stands over the tiles in which this one is: the kind that they are of. It stands beside none of them.
	string KindOf(const Picture &picture, const Picture::List &list, const Picture::Place &chosen)
	{
		const Picture::Text *found = nullptr;
		for(const Picture::Text &text : picture.texts)
			if(text.list == list.name && IsIn(list, text.x, text.y) && text.y < chosen.y && (!found || text.y > found->y)
					&& ranges::none_of(picture.sprites, [&text, &list, &chosen](const Picture::Sprite &tile) {
						return tile.list == list.name && tile.width == chosen.width && tile.height == chosen.height
							&& IsBeside(tile, text.y); }))
				found = &text;
		return found ? Read::Plain(found->text) : string();
	}

	// A screen of which the game tells what stands in the list with the keys, and what is about its chosen row. There the
	// rows are tiles, and the chosen one is a picture whose name says so. Of the other rows and lists nothing is left:
	// the player reaches them with the arrows, or with keys of their own.
	struct Parts {
		Picture list;
		Picture about;
		Picture rest;
		string kind;
		// Otherwise the first is the whole screen, and the others are empty.
		bool isTold = false;
	};

	Parts Split(const Picture &picture, const Read::Words &words)
	{
		const Picture::List *list = ListOf(picture);
		if(!list || ranges::find(picture.texts, list->name, &Picture::Text::list) == picture.texts.end())
			return {picture, {}, {}, {}};
		Parts parts;
		parts.isTold = true;
		parts.list.lists = picture.lists;
		ranges::copy_if(picture.sprites, back_inserter(parts.list.sprites), [list](const Picture::Sprite &sprite) {
			return sprite.list == list->name; });
		parts.rest.buttons = picture.buttons;
		parts.rest.bars = picture.bars;
		for(const Picture::Text &text : picture.texts)
		{
			if(!text.list)
				parts.rest.texts.push_back(text);
			else if(text.list == list->name && text.isChosen)
				parts.list.texts.push_back(text);
			// It stands to the right of the list or under it; a long text of a row can begin before the list.
			else if(text.list == list->name && (text.x > list->x + list->width || text.y >= list->y + list->height))
				parts.about.texts.push_back(text);
		}
		for(const Picture::Sprite &sprite : Tiles(picture, *list, words))
		{
			const Picture::Place &tile = sprite;
			parts.list.areas.push_back({tile, sprite.name});
			for(Picture::Text &text : parts.list.texts)
				if(IsBeside(tile, text.y))
				{
					parts.kind = KindOf(picture, *list, tile);
					// A long one begins before its tile.
					text.x = max(text.x, tile.x);
				}
		}
		return parts;
	}

	// The chosen row of a list has an area behind it. What lies behind a whole list is larger, and what only marks a
	// value does not begin where its row does.
	const Picture::Area *Chosen(const Picture &picture)
	{
		const Picture::List *list = ListOf(picture);
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
		{
			if(list && !IsIn(*list, area.x, Middle(area)))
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

	// Everything that a click can do with a row of the list under this line; without one, with the screen itself.
	vector<Picture::Text> Uses(const Picture &picture, const Picture::Area *line)
	{
		vector<Picture::Text> uses;
		ranges::copy_if(picture.texts, back_inserter(uses), [line](const Picture::Text &text) {
			return IsUse(text) && (!line || (IsWithin(*line, text.x) && text.y > line->y)); });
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

	// Where each row of a list has its number, as the answers in a conversation have, they can differ in height.
	vector<vector<Picture::Text>> Numbered(const Picture &picture, const Picture::Area &chosen)
	{
		const Picture::Text first = RowsAt(picture, chosen).front().front();
		auto rows = RowsOf(picture, [&chosen](const Picture::Text &text) { return IsWithin(chosen, text.x); });
		erase_if(rows, [&first](const vector<Picture::Text> &row) {
			return !IsLabel(first) || !IsLabel(row.front()) || row.front().x != first.x; });
		return rows;
	}

	// What the arrows go through, and the titles over it. The lists that stand beside the one with the chosen row, or on
	// from it, are under a line just as long; without one only the first list has its title said.
	vector<Picture::Place> Reached(const Picture &picture, const Picture::Area *chosen, const Picture::Area *line)
	{
		const bool hasUses = line && !Uses(picture, line).empty();
		vector<Picture::Place> rows(picture.lists.begin(), picture.lists.end());
		const double step = chosen ? ceil(chosen->height) : 0.;
		if(hasUses)
			AddUsable(rows, picture, *line);
		if(chosen && !line)
		{
			const auto numbered = Numbered(picture, *chosen);
			for(const vector<Picture::Text> &row : numbered)
				rows.push_back({chosen->x, row.front().y, chosen->width, 1.});
			if(numbered.empty())
				AddRows(rows, picture, *chosen, RowsAt(picture, *chosen).front().front().y, step);
		}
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

	// What the colour behind a text means, in words. It is said with the first text that stands on it, but for a label:
	// behind the whole row it is about its name, behind one value about that.
	string Meaning(const Picture &picture, const vector<Picture::Text> &row, const Picture::Text &text,
		const Read::Words &words)
	{
		vector<string> meanings;
		for(const Picture::Area &area : picture.areas)
		{
			const auto first = ranges::find_if(row, [&area](const Picture::Text &it) {
				return !IsLabel(it) && IsWithin(area, it.x) && IsBeside(area, it.y); });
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
		{
			string label;
			for(const Picture::Text &text : row)
			{
				if(IsUse(text))
					continue;
				string part = Read::Named(Read::Plain(text.text), words);
				const bool isName = values.empty() || columns.empty();
				const string column = isName ? string() : Read::Plain(Nearest(columns, text).text);
				if(!isName && IsNumber(part))
					part.insert(0, column + ' ');
				if(IsLabel(text) && &text != &row.back())
					label = part;
				else
					Add(values, column, true, Read::Together({exchange(label, {}), part, Meaning(picture, row, text, words)}),
						{text.x, text.y});
			}
		}
		for(const Picture::Sprite &sprite : picture.sprites)
			if(IsBeside(chosen, Middle(sprite)) && sprite.x <= width.x + width.width && sprite.x + sprite.width >= width.x)
				Add(values, {}, true, words("picture: " + sprite.name, {}), sprite);
		return values;
	}

	// What the pictures and colours in this place mean.
	vector<string> On(const Picture::Place &place, const Picture &picture, const Picture &list, const Read::Words &words)
	{
		const auto IsOn = [&place](const Picture::Place &it) {
			return IsWithin(place, it.x) && IsBeside(place, it.y); };
		vector<string> meanings;
		for(const Picture::Sprite &sprite : list.sprites | views::filter(IsOn))
			meanings.push_back(words("picture: " + sprite.name, {}));
		for(const Picture::Area &area : picture.areas | views::filter(IsOn))
			meanings.push_back(words("color: " + area.color, {}));
		erase(meanings, string());
		return meanings;
	}

	// Beside the large tile with the name of the chosen one stand small ones without: what stands on that one is about it
	// as well, and there the game explains it. If more are chosen, of how many each is so.
	void AddIcons(Read::Value &name, const Picture &picture, const Picture &list, const Picture::Area &chosen,
		const Read::Words &words)
	{
		map<string, int> counts;
		int number = 0;
		for(const Picture::Area &icon : list.areas)
		{
			if(&icon == &chosen)
				continue;
			const Picture::Place &spot = icon;
			const vector<string> meanings = On(spot, picture, list, words);
			if(!number || (counts.size() == 1 && !meanings.empty()))
				name.place = spot;
			++number;
			++counts[words("tile: " + icon.color, {})];
			for(const string &meaning : meanings)
				++counts[meaning];
		}
		for(const auto &[state, count] : counts)
		{
			const string several = words("layer: several", {{"<number>", to_string(count)}, {"<state>", state}});
			if(number > 1)
				name.text = Read::Together({name.text, several});
			else if(state != words("tile: " + list.areas.back().color, {}))
				name.text = Read::Together({name.text, state});
		}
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

	// What is said in another way than as a value: what the arrows reach with the titles over it, the names of the bars,
	// what Enter does where there is no list, and a field with its label.
	vector<Picture::Place> Said(const Picture &picture, const Picture::Area *chosen, const Picture::Area *line,
		const Picture::Area *field)
	{
		vector<Picture::Place> said = Reached(picture, chosen, line);
		for(const Picture::Bar &bar : picture.bars)
			if(const Picture::Text *name = NameOver(picture, bar))
				said.push_back({name->x, name->y, 1., 1.});
		if(!line)
			for(const Picture::Text &use : Uses(picture, line))
				said.push_back({use.x, use.y, 1., 1.});
		if(field)
			said.push_back(*field);
		if(const Picture::Text *label = field ? LabelOf(picture, *field) : nullptr)
			said.push_back({label->x, label->y, 1., 1.});
		return said;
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
		return {letter ? string(1, button.key) : button.label, Read::Together(parts), button.key, button.isActive, 0., place};
	}

	// Without the underscores, and with one space between two words.
	string Bare(const string &line)
	{
		string bare;
		for(const char c : line)
		{
			const bool isSpace = isspace(static_cast<unsigned char>(c));
			if(c != '_' && !(isSpace && (bare.empty() || bare.ends_with(' '))))
				bare += isSpace ? ' ' : c;
		}
		if(bare.ends_with(' '))
			bare.pop_back();
		return bare;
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

	// What stands between brackets in a label can change with the value: "cost (99%):" and "cost:" are the same.
	string NameOf(const string &label)
	{
		return Bare(label.substr(0, label.find_first_of({'(', ':'})));
	}

	// The names over the numbers in the next rows, where no line stands between: "energy" and "heat".
	bool AreNames(const vector<Picture::Text> &row)
	{
		return row.size() > 1 && ranges::none_of(row, [](const Picture::Text &text) {
			return IsLabel(text) || IsNumber(text.text); });
	}

	bool HaveNames(const vector<Picture::Text> &row, const vector<Picture::Text> &names)
	{
		return !names.empty() && row.size() == names.size() + 1 && IsLabel(row.front())
			&& all_of(next(row.begin()), row.end(), [](const Picture::Text &text) { return IsNumber(text.text); });
	}

	// One thing that stands in a row: where it begins, its label if it has one, and its parts, the label among them.
	struct Loose {
		Picture::Place place;
		string label;
		vector<string> parts;
	};

	// Two may stand at the same height: each begins at its label.
	vector<Loose> ThingsIn(const Picture &picture, const vector<Picture::Text> &row, const Read::Words &words)
	{
		vector<Loose> things;
		for(const Picture::Text &text : row)
		{
			const bool isAfterLabel = !things.empty() && things.back().label == things.back().parts.back();
			// A label without its value says nothing.
			if(text.text.empty() && isAfterLabel)
				things.pop_back();
			if(text.text.empty())
				continue;
			string part = Read::Named(Read::Plain(text.text), words);
			if(things.empty() || IsLabel(text))
				things.push_back({{text.x, text.y}, IsLabel(text) ? part : string(), {}});
			else if(IsNumber(part) && !isAfterLabel)
				part.insert(0, ColumnOf(picture, text));
			things.back().parts.push_back(part);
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
		vector<Picture::Text> names;
		for(auto it = rows.begin(); it != rows.end(); ++it)
		{
			vector<Picture::Text> &row = *it;
			if(AreNames(row) && next(it) != rows.end() && HaveNames(*next(it), row))
			{
				names = row;
				continue;
			}
			if(HaveNames(row, names))
				for(size_t i = 0; i < names.size(); ++i)
					row[i + 1].text.insert(0, names[i].text + ' ');
			for(const Loose &thing : ThingsIn(picture, row, words))
			{
				if(title.empty())
					place = thing.place;
				title = Read::Sentences({title, Read::Together(thing.parts)});
				if(!IsTitle(picture, row.front()) && !title.ends_with(','))
					Add(values, NameOf(thing.label), false, exchange(title, {}), place);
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
	vector<string> lines = Paragraphs(text);
	const auto IsBlank = [](const string &line) { return Bare(line).empty(); };
	while(!lines.empty() && IsBlank(lines.back()))
		lines.pop_back();
	lines.erase(lines.begin(), ranges::find_if_not(lines, IsBlank));
	const bool hasBlank = ranges::any_of(lines, IsBlank);

	string plain;
	bool isAfterBlank = false;
	for(const string &line : lines)
	{
		const string bare = Bare(line);
		const bool isParagraph = !plain.empty() && (exchange(isAfterBlank, bare.empty()) || !hasBlank);
		if(bare.empty())
			continue;
		if(islower(static_cast<unsigned char>(line.front())) && !plain.empty())
			plain += ' ' + bare;
		else if(isParagraph)
			plain += '\n' + bare;
		else
			plain = Sentences({plain, bare});
	}
	return plain;
}



vector<string> Read::Paragraphs(const string &plain)
{
	vector<string> lines;
	for(const auto &line : views::split(plain, '\n'))
		lines.emplace_back(line.begin(), line.end());
	return lines;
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
		// The end of a sentence may stand before a quote or a bracket.
		const auto backwards = text | views::reverse;
		const auto last = ranges::find_if(backwards, [](char c) { return c != '"' && c != ')'; });
		const char end = last == backwards.end() ? ' ' : *last;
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
	Parts parts = Split(picture, words);
	const Picture &main = parts.list;
	const Picture::Area *field = Field(main);
	const Picture::Area *chosen = field ? nullptr : Chosen(main);
	const auto first = ranges::find_if(main.areas, IsLine);
	const Picture::Area *line = chosen ? LineOver(main, *chosen) : first == main.areas.end() ? nullptr : &*first;
	AddList(main, chosen, line, words);
	if(!parts.kind.empty())
		title = parts.kind;
	AddOthers(picture, words);
	if(chosen)
		values = Row(main, *chosen, HeadingOf(main, line).columns, words);
	if(chosen && parts.isTold)
		AddIcons(values.front(), picture, main, *chosen, words);
	if(field)
		AddField(main, *field, words);
	else
		AddRow(main, words);
	// Over it stands its name again.
	const auto top = ranges::min_element(parts.about.texts, {}, &Picture::Text::y);
	if(top != parts.about.texts.end() && Plain(top->text) == thing)
		parts.about.texts.erase(top);
	AddLoose(values, parts.about, {}, words);
	for(Value &value : values)
		value.isOfRow = !value.isInRow;
	const Picture &rest = parts.isTold ? parts.rest : main;
	AddLoose(values, rest, Said(rest, parts.isTold ? nullptr : chosen, line, field), words);
	MarkAbout(chosen);
	for(const Picture::Sprite &ship : picture.outlines)
		AddShip(ship, words);
	AddThings(picture, words);
	for(const Picture *it : under)
		AddUnder(*it, words);
}



void Read::AddToRow(const string &text)
{
	row = Together({row, text});
	values.insert(values.begin(), {text, 0, true, text, place});
}



span<const Read::Thing> Read::Things() const
{
	if(!button.empty())
		return {};
	return bars.empty() ? buttons : bars;
}



void Read::AddList(const Picture &picture, const Picture::Area *chosen, const Picture::Area *line, const Words &words)
{
	const Heading heading = HeadingOf(picture, line);
	const vector<Picture::Text> found = Uses(picture, line);
	const Picture::List *list = ListOf(picture);
	title = list ? words("list: " + list->name, {}) : heading.title;
	isList = list || chosen || (line && !found.empty());
	for(const Picture::Text &use : found)
		if(chosen ? IsBeside(*chosen, use.y) : !line)
			uses.push_back(UseOf(use, heading.columns));
	// The game does the first of them with Enter.
	if(!uses.empty())
		uses.front() = words("layer: enter", {{"<use>", uses.front()}});
	// Every answer is something to do.
	if(chosen && !line)
		for(const vector<Picture::Text> &answer : Numbered(picture, *chosen))
			if(!IsBeside(*chosen, answer.front().y))
				uses.push_back(Named(Together({Plain(answer.front().text), Plain(answer.back().text)}), words));
	for(const Picture::Text &column : heading.columns)
		if(ranges::find(found, column.x, &Picture::Text::x) == found.end())
			columns.push_back(Plain(column.text));
}



void Read::AddOthers(const Picture &picture, const Words &words)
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
		const Parts parts = Split(other, words);
		if(!parts.isTold)
			continue;
		if(const Picture::Area *chosen = Chosen(parts.list))
		{
			vector<Value> there = Row(parts.list, *chosen, {}, words);
			AddIcons(there.front(), picture, parts.list, *chosen, words);
			aside.push_back(there.front());
			for(const Value &value : there | views::drop(1))
				aside.back().text = Together({aside.back().text, value.text});
			others.back() = Together({others.back(), aside.back().text});
		}
		else
		{
			const string none = words("layer: none", {});
			aside.push_back({{}, 0, false, Together({words("list: " + list.name, {}), none})});
			others.back() = Together({others.back(), none});
		}
	}
}



void Read::AddRow(const Picture &picture, const Words &words)
{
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
	else if(!uses.empty())
	{
		const Picture::Text use = *ranges::find_if(picture.texts, IsUse);
		row = thing = exchange(uses, {}).front();
		place = {use.x, use.y};
	}
}



void Read::AddField(const Picture &picture, const Picture::Area &field, const Words &words)
{
	const auto typed = ranges::find_if(picture.texts, [&field](const Picture::Text &text) {
		return IsWithin(field, text.x) && IsBeside(field, text.y); });
	input = typed == picture.texts.end() ? string() : typed->text;
	if(!input->empty())
	{
		const string last(1, input->back());
		sign = isupper(static_cast<unsigned char>(last.front())) ? words("layer: capital", {{"<letter>", last}})
			: last == " " ? words("layer: space", {}) : Named(last, words);
	}
	const Picture::Text *label = LabelOf(picture, field);
	thing = label ? Plain(label->text) : words("layer: field", {});
	row = Together({thing, input->empty() ? words("layer: empty", {}) : Named(*input, words)});
	const Picture::Place &spot = field;
	place = spot;
}



void Read::AddShip(const Picture::Sprite &ship, const Words &words)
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
	if(!title.empty() || !columns.empty())
		return;
	auto loose = values | views::filter([](const Value &value) { return !value.isInRow; });
	if(loose.empty())
		return;
	// Over a list all that stands in its column. Elsewhere the first text, and if that has no label what goes on under it.
	const Value &first = loose.front();
	const auto IsPart = [&first, chosen](const Value &value) {
		if(chosen)
			return IsWithin(*chosen, value.place.x) && value.place.y < chosen->y;
		return &value == &first || (first.name.empty() && value.name.empty() && value.place.x == first.place.x);
	};
	for(Value &value : loose)
		value.isAbout = IsPart(value);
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
		if(isList && it.key)
		{
			Add(values, buttons.back().name, false, buttons.back().text, it);
			values.back().isButton = true;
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
