/* test_chart.cpp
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
#include "../../../../source/layer/Chart.h"

// ... and any system includes needed for the test file.
#include "../../../../source/GameData.h"
#include "../../../../source/layer/Layer.h"
#include "../../../../source/MapDetailPanel.h"
#include "pilot.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/System.h"

#include <algorithm>
#include <string>

namespace { // test namespace

// #region mock data
// The map of the game, opened in a saved game.
struct Opened {
	explicit Opened(PlayerInfo &player)
		: panel(player), chart(Layer::Get().chart) {}

	std::string Row() const { return chart.Tell({}, Words).row; }

	std::string Pressed(SDL_Keycode key)
	{
		chart.Press(key, KMOD_NONE, {}, Words);
		return Row();
	}

	// The value of the place with this name, or nothing.
	std::string Value(const std::string &name) const
	{
		const Read now = chart.Tell({}, Words);
		const auto it = std::ranges::find(now.values, name, &Read::Value::name);
		return it == now.values.end() ? std::string() : it->text;
	}


	MapDetailPanel panel;
	Chart &chart;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "A mission to a system that the game has closed is on the map, without its colours", "[layer][chart]" ) {
	World();
	Loaded pilot(Mission("", "Bunker"));
	{
		const Opened map(pilot.player);
		CHECK( map.Row() == "Shut, no known route, east, unexplored, Parcel, Bunker" );
		CHECK( map.Value("layer: reputation") == "reputation: unexplored" );
	}
	// The player was there before that, and the map had a colour for it then.
	pilot.player.Visit(*GameData::Systems().Get("Shut"));
	CHECK( Opened(pilot.player).Value("layer: reputation").empty() );
}

TEST_CASE( "What a wormhole leads to is not told, nor a price as if that were known", "[layer][chart]" ) {
	World();
	Loaded pilot;
	const System &rim = *GameData::Systems().Get("Rim");
	pilot.player.SetSystem(rim);
	pilot.player.Flagship()->SetSystem(&rim);
	pilot.player.Visit(rim);
	Opened map(pilot.player);
	CHECK_FALSE( map.Value("layer: reputation").empty() );
	CHECK( map.Pressed(SDLK_RIGHT) == "???, wormhole" );
	CHECK( map.Value("layer: reputation").empty() );
}
// #endregion unit tests



} // test namespace
