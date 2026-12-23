/* test_events.cpp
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
#include "../../../../source/layer/Events.h"

// ... and any system includes needed for the test file.
#include "controls.h"
#include "../../../../source/GameData.h"
#include "../../../../source/PlayerInfo.h"
#include "../../../../source/image/SpriteLoadManager.h"
#include "../../../../source/TaskQueue.h"
#include "../../../../source/UniverseObjects.h"

#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Texts = std::vector<std::string>;

// The sentences of the layer, loaded as the game does it; and nothing else of what it loads.
void Load(UniverseObjects &universe)
{
	const std::filesystem::path folder = std::filesystem::temp_directory_path()
		/ ("endless sky test_events " + std::to_string(std::random_device()()));
	std::filesystem::create_directories(folder / "data");
	std::filesystem::copy_file("../data/_ui/layer.txt", folder / "data" / "layer.txt");
	const PlayerInfo player;
	const std::vector<std::filesystem::path> sources = {folder};
	TaskQueue queue;
	SpriteLoadManager::Init(queue, {});
	universe.Load(queue, sources, player, nullptr).wait();
	std::filesystem::remove_all(folder);
}
// #endregion mock data



// #region unit tests
TEST_CASE( "A pause and fast forward are said when they begin and when they end, each by itself", "[layer][events]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	LoadControls(SCREEN_READER);
	Events events;
	// Fast forward can be on from the start, but there are no sentences yet.
	CHECK( events.Step(false, true).empty() );
	Load(universe);
	CHECK( events.Step(false, true) == Texts{"Fast forward on."} );
	CHECK( events.Step(false, true).empty() );
	CHECK( events.Step(true, true) == Texts{"Paused."} );
	CHECK( events.Step(true, false) == Texts{"Fast forward off."} );
	CHECK( events.Step(false, false) == Texts{"Resumed."} );
}

TEST_CASE( "A controls profile that leaves out a command of ours is named, once", "[layer][events]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe);
	Events events;
	LoadControls(SCREEN_READER);
	CHECK( events.Step(false, false).empty() );
	LoadControls("Modern (WASD)");
	const Texts texts = events.Step(false, false);
	REQUIRE( texts.size() == 1 );
	CHECK( texts[0].find("\"Modern (WASD)\"") != std::string::npos );
	CHECK( texts[0].find("\"Default: " + SCREEN_READER + "\"") != std::string::npos );
	CHECK( events.Step(false, false).empty() );
}
// #endregion unit tests



} // test namespace
