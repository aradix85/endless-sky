/* test_read.cpp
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

#include "es-test.hpp"

// Include only the tested class's header.
#include "../../../../source/layer/Read.h"

// ... and any system includes needed for the test file.
#include "../../../../source/DataFile.h"
#include "../../../../source/DataNode.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Rows = std::vector<std::vector<std::string>>;

Rows Texts(const std::vector<Picture::Text> &texts)
{
	Rows rows;
	for(const auto &row : Read::Rows(texts))
	{
		rows.emplace_back();
		for(const Picture::Text &text : row)
			rows.back().push_back(text.text);
	}
	return rows;
}

// Every screen of the game as it was drawn, kept by tools/tour.py: the texts of each panel.
std::vector<std::vector<Picture::Text>> Panels(const std::filesystem::path &path)
{
	std::vector<std::vector<Picture::Text>> panels;
	for(const DataNode &moment : DataFile(path))
		for(const DataNode &panel : moment)
		{
			panels.emplace_back();
			for(const DataNode &it : panel)
				if(it.Token(0) == "text")
					panels.back().push_back({it.Value(2), it.Value(3), it.Value(4), it.Token(1)});
		}
	return panels;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Texts are read by row, and from left to right", "[layer][read]" ) {
	CHECK( Read::Rows({}).empty() );
	const Rows rows = Texts({
		{200., 50., 1., "335"},
		{100., 50., 1., "Food"},
		{100., 10., 1., "Title"},
	});
	CHECK( rows == Rows{{"Title"}, {"Food", "335"}} );
}

TEST_CASE( "Rows that nearly touch stay apart, in whatever order they are drawn", "[layer][read]" ) {
	const Picture::Text a = {30., 0., 1., "a"};
	const Picture::Text b = {20., 5., 1., "b"};
	const Picture::Text c = {10., 10., 1., "c"};
	const Rows rows = {{"a"}, {"b"}, {"c"}};
	CHECK( Texts({a, b, c}) == rows );
	CHECK( Texts({a, c, b}) == rows );
	CHECK( Texts({b, a, c}) == rows );
	CHECK( Texts({b, c, a}) == rows );
	CHECK( Texts({c, a, b}) == rows );
	CHECK( Texts({c, b, a}) == rows );
}

TEST_CASE( "The rows of a screen are those that are seen", "[layer][read]" ) {
	const auto Has = [](const std::string &screen, const std::vector<std::string> &row) {
		for(const std::vector<Picture::Text> &texts : Panels("unit/data/screens/" + screen + ".txt"))
			if(std::ranges::count(Texts(texts), row))
				return true;
		return false;
	};
	CHECK( Has("trading", {"Metal", "471", "(high)", "4", "[buy]", "[sell]", "1"}) );
	// At the other side of the screen the name of the system stands five points lower.
	CHECK( Has("flight", {"Navigation:"}) );
	// On the map another name stands one point lower.
	CHECK( Has("map of ships", {"Merak"}) );
}
// #endregion unit tests

} // test namespace
