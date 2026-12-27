/* test_board.cpp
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
#include "../../../../source/layer/Board.h"

// ... and any system includes needed for the test file.
#include "../../../../source/layer/Picture.h"
#include "../../../../source/layer/Read.h"
#include "screens.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region unit tests
TEST_CASE( "The room beside the lists is told whatever goes by behind it on the map", "[layer][board]" ) {
	Picture picture = Kept("job board", "opened");
	// The name of a region is a picture on the map, and that moves.
	picture.sprites.push_back({{-1000., -1000., 2000., 2000.}, "label/rim"});
	std::vector<std::string> told;
	for(const Read::Value &value : Board::Room(picture, Words))
		told.push_back(value.name + " / " + value.text);
	const std::vector<std::string> expected = {"cargo space free / cargo space free: 45 tons",
		"passenger space / passenger space: 6 bunks", "today's date / today's date: Thu, 25 Nov 3013"};
	CHECK( told == expected );
}
// #endregion unit tests



} // test namespace
