/* Loose.cpp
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

#include "Loose.h"

#include "Table.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <utility>

using namespace std;

namespace {
	// One thing that stands in a row: where it begins, its label if it has one, and its parts, the label among them.
	struct Thing {
		Picture::Place place;
		string label;
		vector<string> parts;
	};

	// What is said in no other way: not in one of these places, or on a button.
	bool IsLoose(const Picture &picture, const vector<Picture::Place> &said, const Picture::Text &text)
	{
		return ranges::none_of(said, [&text](const Picture::Place &place) {
				return place.SpansX(text.x) && place.SpansY(text.y); })
			&& ranges::find(picture.buttons, text.text, &Picture::Button::label) == picture.buttons.end();
	}

	bool IsTitle(const Picture &picture, const Picture::Text &text)
	{
		return ranges::any_of(picture.areas, [&picture, &text](const Picture::Area &area) {
			const auto over = area.IsLine() ? Table::Over(picture, area) : vector<Picture::Text>();
			return !over.empty() && over.front().x == text.x && over.front().y == text.y; });
	}

	// Labels with nothing beside them stand over their values: the nearest row under them, if that has one for each.
	void JoinLabels(vector<vector<Picture::Text>> &rows)
	{
		for(auto row = rows.begin(); row != rows.end(); ++row)
		{
			const Picture::Text &label = row->front();
			const auto found = ranges::min_element(next(row), rows.end(), {}, [&label](const vector<Picture::Text> &under) {
				const Picture::Text &text = Table::Nearest(under, label);
				return hypot(text.x - label.x, text.y - label.y); });
			if(!ranges::all_of(*row, &Picture::Text::IsLabel) || found == rows.end() || found->size() != row->size()
					|| ranges::any_of(*found, &Picture::Text::IsLabel))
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

	// What stands between brackets in a label can change with the value: "cost (99%):" and "cost:" are the same.
	string NameOf(const string &label)
	{
		return Wording::Bare(label.substr(0, label.find_first_of({'(', ':'})));
	}

	// The names over the numbers in the next rows, where no line stands between: "energy" and "heat".
	bool AreNames(const vector<Picture::Text> &row)
	{
		return row.size() > 1 && ranges::none_of(row, [](const Picture::Text &text) {
			return text.IsLabel() || Wording::IsNumber(text.text); });
	}

	bool HaveNames(const vector<Picture::Text> &row, const vector<Picture::Text> &names)
	{
		return !names.empty() && row.size() == names.size() + 1 && row.front().IsLabel()
			&& all_of(next(row.begin()), row.end(), [](const Picture::Text &text) { return Wording::IsNumber(text.text); });
	}

	// What the picture means at which a text begins: that its checkbox is on.
	string MeaningAt(const Picture &picture, const Picture::Text &text, const Wording::Words &words)
	{
		string meaning;
		for(const Picture::Sprite &sprite : picture.sprites)
			if(meaning.empty() && sprite.SpansX(text.x) && sprite.SpansY(text.y))
				meaning = words("picture: " + sprite.name, {});
		return meaning;
	}

	// Two may stand at the same height: each begins at its label.
	vector<Thing> ThingsIn(const Picture &picture, const vector<Picture::Text> &row, const Wording::Words &words)
	{
		vector<Thing> things;
		for(const Picture::Text &text : row)
		{
			const bool isAfterLabel = !things.empty() && things.back().label == things.back().parts.back();
			// A label without its value says nothing.
			if(text.text.empty() && isAfterLabel)
				things.pop_back();
			if(text.text.empty())
				continue;
			string part = Wording::Named(Wording::Plain(text.text), words);
			if(things.empty() || text.IsLabel())
				things.push_back({{text.x, text.y}, text.IsLabel() ? part : string(), {}});
			else if(Wording::IsNumber(part) && !isAfterLabel)
				part.insert(0, Table::ColumnOf(picture, text));
			things.back().parts.push_back(Wording::Together({part, MeaningAt(picture, text, words)}));
		}
		return things;
	}
}



vector<Loose> Loose::In(const Picture &picture, const vector<Picture::Place> &said, const Wording::Words &words)
{
	vector<Loose> found;
	// What stands over a line is the title of the first thing under it, and there that begins; but if it is a label or
	// has a value it says something by itself. And what ends with a comma goes on in the next row.
	string title;
	Picture::Place place;
	vector<Picture::Text> loose;
	ranges::copy_if(picture.texts, back_inserter(loose), [&picture, &said](const Picture::Text &text) {
		return IsLoose(picture, said, text); });
	auto rows = Picture::Rows(std::move(loose));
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
		for(const Thing &thing : ThingsIn(picture, row, words))
		{
			if(title.empty())
				place = thing.place;
			title = Wording::Sentences({title, Wording::Together(thing.parts)});
			const bool isOnlyTitle = thing.label.empty() && thing.parts.size() == 1 && IsTitle(picture, row.front());
			if(!title.empty() && !title.ends_with(',') && !isOnlyTitle)
				found.push_back({NameOf(thing.label), exchange(title, {}), place});
		}
	}
	if(!title.empty())
		found.push_back({{}, title, place});
	return found;
}
