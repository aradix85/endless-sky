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
#include <utility>

using namespace std;

namespace {
	// A heading stands on a line, and the list under it is as wide as that line.
	bool IsLine(const Picture::Area &area)
	{
		return area.height == 1. && area.width > 1.;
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
		ranges::copy_if(picture.texts, back_inserter(texts), is);
		return Read::Rows(std::move(texts));
	}

	vector<vector<Picture::Text>> RowsAt(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area &width = *Width(picture, place);
		return RowsOf(picture, [&place, &width](const Picture::Text &text) {
			return IsWithin(width, text.x) && IsBeside(place, text.y); });
	}

	// The chosen row of a list has an area behind it. What lies behind a whole list is larger, and what only marks a
	// value does not begin where its row does.
	const Picture::Area *Chosen(const Picture &picture)
	{
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
		{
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

	// What the arrows go through, and the titles over it. The lists that stand beside the one with the chosen row, or on
	// from it, are under a line just as long.
	vector<Picture::Place> Reached(const Picture &picture, const Picture::Area *chosen, const Picture::Area *line)
	{
		vector<Picture::Place> rows;
		const double step = chosen ? ceil(chosen->height) : 0.;
		if(chosen && !line)
			AddRows(rows, picture, *chosen, RowsAt(picture, *chosen).front().front().y, step);
		for(const Picture::Area &area : picture.areas)
			if(line && IsLine(area) && area.width == line->width)
			{
				for(const Picture::Text &title : Over(picture, area))
					rows.push_back({area.x, title.y, area.width, 1.});
				const auto under = RowsOf(picture, [&area](const Picture::Text &text) {
					return IsWithin(area, text.x) && text.y > area.y; });
				if(chosen && !under.empty())
					AddRows(rows, picture, area, under.front().front().y, step);
			}
		return rows;
	}

	bool IsNumber(const string &text)
	{
		return ranges::any_of(text, [](unsigned char c) { return isdigit(c); })
			&& ranges::none_of(text, [](unsigned char c) { return isalpha(c) || isspace(c); });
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

	// The texts of a row, and in words what its pictures and colours mean. Before a number that stands bare comes the
	// name of its column.
	vector<Read::Value> Row(const Picture &picture, const Picture::Area &chosen, const vector<Picture::Text> &heading,
		const Read::Words &words)
	{
		const Picture::Area &width = *Width(picture, chosen);
		vector<Read::Value> values;
		for(const vector<Picture::Text> &row : RowsAt(picture, chosen))
			for(const Picture::Text &text : row)
			{
				string part = Read::Named(Read::Plain(text.text), words);
				if(values.empty() || heading.size() <= 1)
				{
					Add(values, {}, true, part, {text.x, text.y});
					continue;
				}
				const string column = Read::Plain(ranges::min_element(heading.begin() + 1, heading.end(), {},
					[&text](const Picture::Text &name) { return abs(name.x - text.x); })->text);
				if(IsNumber(part))
					part.insert(0, column + ' ');
				Add(values, column, true, part, {text.x, text.y});
			}
		for(const Picture::Sprite &sprite : picture.sprites)
			if(IsBeside(chosen, Middle(sprite)) && sprite.x <= width.x + width.width && sprite.x + sprite.width >= width.x)
				Add(values, {}, true, words("picture: " + sprite.name, {}), sprite);
		for(const Picture::Area &area : picture.areas)
			if(IsBeside(chosen, Middle(area)) && IsWithin(width, area.x))
				Add(values, {}, true, words("color: " + area.color, {}), area);
		return values;
	}

	// The name of a bar stands over it.
	const Picture::Text *NameOver(const Picture &picture, const Picture::Bar &bar)
	{
		const Picture::Text *found = nullptr;
		for(const Picture::Text &text : picture.texts)
			if(text.y < bar.y && IsWithin(bar, text.x) && (!found || text.y >= found->y))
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
		return {bar.name, words("layer: bar", {{"<name>", name}, {"<percent>", percent}}), '\0', bar.value, place};
	}

	Read::Thing Button(const Picture::Button &button, const Read::Words &words)
	{
		vector<string> parts = {Read::Plain(button.label)};
		if(button.key)
			parts.emplace_back(1, static_cast<char>(toupper(static_cast<unsigned char>(button.key))));
		if(!button.isActive)
			parts.push_back(words("layer: unavailable", {}));
		const Picture::Place &place = button;
		return {button.label, Read::Together(parts), button.key, 0., place};
	}

	// What is said in no other way: not in a list or over it, on a button, or as the name of a bar.
	bool IsLoose(const Picture &picture, const vector<Picture::Place> &reached, const Picture::Text &text)
	{
		return ranges::none_of(reached, [&text](const Picture::Place &place) {
				return IsWithin(place, text.x) && IsBeside(place, text.y); })
			&& ranges::find(picture.buttons, text.text, &Picture::Button::label) == picture.buttons.end()
			&& ranges::none_of(picture.bars, [&picture, &text](const Picture::Bar &bar) {
				return NameOver(picture, bar) == &text; });
	}

	bool IsTitle(const Picture &picture, const Picture::Text &text)
	{
		return ranges::any_of(picture.areas, [&picture, &text](const Picture::Area &area) {
			const auto over = IsLine(area) ? Over(picture, area) : vector<Picture::Text>();
			return !over.empty() && over.front().x == text.x && over.front().y == text.y; });
	}

	// All that is loose, from top to bottom. What stands over a line is the title of the first thing under it, and there
	// that begins.
	void AddLoose(vector<Read::Value> &values, const Picture &picture, const vector<Picture::Place> &reached,
		const Read::Words &words)
	{
		string title;
		Picture::Place place;
		for(const vector<Picture::Text> &row : RowsOf(picture, [&picture, &reached](const Picture::Text &text) {
				return IsLoose(picture, reached, text); }))
		{
			// Two things may stand at the same height: each begins at its label.
			vector<pair<Picture::Place, vector<string>>> things;
			for(const Picture::Text &text : row)
			{
				const string part = Read::Named(Read::Plain(text.text), words);
				if(things.empty() || part.ends_with(':'))
					things.push_back({{text.x, text.y}, {}});
				things.back().second.push_back(part);
			}
			for(const auto &[start, thing] : things)
			{
				if(title.empty())
					place = start;
				title = Read::Sentences({title, Read::Together(thing)});
				if(!IsTitle(picture, row.front()))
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
	for(const char c : text)
	{
		if(c == '\n' && !plain.empty() && isalnum(static_cast<unsigned char>(plain.back())))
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
	if(text.size() == 1)
		return Sign(text, words);
	for(size_t start = text.find('"'); start != string::npos; start = text.find('"', start + 1))
		if(start + 2 < text.size() && text[start + 2] == '"')
			text.replace(start + 1, 1, Sign(text.substr(start + 1, 1), words));
	return text;
}



string Read::Sentences(const vector<string> &parts)
{
	string text;
	for(const string &part : parts)
	{
		const char end = text.empty() ? ' ' : text.back();
		if(!text.empty() && !part.empty())
			text += end == '.' || end == ':' || end == '?' || end == '!' ? " " : ". ";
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



Read::Read(const Picture &picture, const Words &words)
{
	const Picture::Area *chosen = Chosen(picture);
	const auto first = ranges::find_if(picture.areas, IsLine);
	const Picture::Area *line = chosen ? LineOver(picture, *chosen) : first == picture.areas.end() ? nullptr : &*first;
	const vector<Picture::Text> over = line ? Over(picture, *line) : vector<Picture::Text>();
	for(const Picture::Text &text : over)
		if(title.empty())
			title = Plain(text.text);
		else
			columns.push_back(Plain(text.text));
	if(chosen)
		values = Row(picture, *chosen, over, words);
	if(!values.empty())
	{
		vector<string> parts(values.size());
		ranges::transform(values, parts.begin(), &Value::text);
		row = Together(parts);
		thing = parts.front();
		place = values.front().place;
		values.erase(values.begin());
	}
	AddLoose(values, picture, Reached(picture, chosen, line), words);

	for(const Picture::Bar &bar : picture.bars)
	{
		bars.push_back(Bar(picture, bar, words));
		// Beside a list of the game the arrows do not come there.
		if(chosen)
			Add(values, bar.name, false, bars.back().text, bar);
	}
	for(const Picture::Button &it : picture.buttons)
	{
		buttons.push_back(Button(it, words));
		if(it.isChosen && it.key)
			page = Plain(it.label);
		else if(it.isChosen)
		{
			button = buttons.back().text;
			buttons.back().text = Together({button, words("layer: chosen", {})});
		}
	}
}



const vector<Read::Thing> &Read::Things() const
{
	return bars.empty() ? buttons : bars;
}
