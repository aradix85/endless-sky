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

	vector<vector<Picture::Text>> RowsAt(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area &width = *Width(picture, place);
		vector<Picture::Text> texts;
		ranges::copy_if(picture.texts, back_inserter(texts), [&place, &width](const Picture::Text &text) {
			return IsWithin(width, text.x) && IsBeside(place, text.y); });
		return Read::Rows(std::move(texts));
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
		vector<Picture::Text> texts;
		ranges::copy_if(picture.texts, back_inserter(texts), [&line](const Picture::Text &text) {
			return IsWithin(line, text.x) && text.y < line.y && text.isInSight; });
		const auto rows = Read::Rows(std::move(texts));
		return rows.empty() ? vector<Picture::Text>() : rows.back();
	}

	// As it is seen: an underscore only marks the letter after it, and a line break is a space.
	string Plain(const string &text)
	{
		string plain;
		for(const char c : text)
		{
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

	// Parts of one thing.
	string Together(const vector<string> &parts)
	{
		string text;
		for(const string &part : parts)
			if(!part.empty())
				text += (text.empty() ? string() : ", ") + part;
		return text;
	}

	// The texts of a row, and in words what its pictures and colours mean. Before a number that stands bare comes the
	// name of its column.
	string Row(const Picture &picture, const Picture::Area &chosen, const vector<Picture::Text> &heading,
		const Read::Words &words)
	{
		const Picture::Area &width = *Width(picture, chosen);
		vector<string> parts;
		for(const vector<Picture::Text> &row : RowsAt(picture, chosen))
			for(const Picture::Text &text : row)
			{
				string part = Read::Named(Plain(text.text), words);
				if(!parts.empty() && heading.size() > 1 && IsNumber(part))
				{
					const auto column = ranges::min_element(heading.begin() + 1, heading.end(), {},
						[&text](const Picture::Text &name) { return abs(name.x - text.x); });
					part.insert(0, Plain(column->text) + ' ');
				}
				parts.push_back(part);
			}
		for(const Picture::Sprite &sprite : picture.sprites)
			if(IsBeside(chosen, Middle(sprite)) && sprite.x <= width.x + width.width && sprite.x + sprite.width >= width.x)
				parts.push_back(words("picture: " + sprite.name, {}));
		for(const Picture::Area &area : picture.areas)
			if(IsBeside(chosen, Middle(area)) && IsWithin(width, area.x))
				parts.push_back(words("color: " + area.color, {}));
		return Together(parts);
	}

	// The name of a bar stands over it, but for those that have none on the screen.
	Read::Thing Bar(const Picture &picture, const Picture::Bar &bar, const Read::Words &words)
	{
		string name = words("bar: " + bar.name, {});
		if(name.empty())
			for(const vector<Picture::Text> &row : Read::Rows(picture.texts))
				for(const Picture::Text &text : row)
					if(text.y < bar.y && IsWithin(bar, text.x))
						name = Plain(text.text);
		const string percent = to_string(lround(bar.value * 100.));
		return {bar.name, words("layer: bar", {{"<name>", name}, {"<percent>", percent}}), '\0', bar.value,
			{bar.x, bar.y, bar.width, bar.height}};
	}

	Read::Thing Button(const Picture::Button &button, const Read::Words &words)
	{
		vector<string> parts = {Plain(button.label)};
		if(button.key)
			parts.emplace_back(1, static_cast<char>(toupper(static_cast<unsigned char>(button.key))));
		if(!button.isActive)
			parts.push_back(words("layer: unavailable", {}));
		return {button.label, Together(parts), button.key};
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
		row = Row(picture, *chosen, over, words);

	for(const Picture::Bar &bar : picture.bars)
		bars.push_back(Bar(picture, bar, words));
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

	vector<string> paragraphs;
	for(const Picture::Text &text : picture.texts)
	{
		if(text.isWrapped)
			paragraphs.push_back(Plain(text.text));
		if(!chosen || !IsWithin(*Width(picture, *chosen), text.x) || !IsBeside(*chosen, text.y))
			around.push_back({text.x, text.y, text.brightness, Plain(text.text)});
	}
	prose = Sentences(paragraphs);
}



const vector<Read::Thing> &Read::Things() const
{
	return bars.empty() ? buttons : bars;
}
