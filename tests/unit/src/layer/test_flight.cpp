/* test_flight.cpp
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
#include "../../../../source/layer/Flight.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/Command.h"
#include "../../../../source/Engine.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Minable.h"
#include "../../../../source/Outfit.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/Point.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/SystemEntry.h"

#include <memory>
#include <string>

namespace { // test namespace

// #region mock data
// A pilot in space, with the engine of the game; it only looks, so nothing there moves.
struct Space : Pilot {
	Space()
		: engine(player)
	{
		// What is chosen as the player arrives is no news.
		Frame();
	}

	// One frame: what is said then.
	std::string Frame()
	{
		engine.Step(true);
		Command show;
		std::string said;
		for(const std::string &text : flight.Step(engine, player, show, true, false, Words))
			said += text;
		return said;
	}

	std::string Pressed(const Command &command)
	{
		flight.Press(command);
		return Frame();
	}


	Engine engine;
	Flight flight;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "In flight the values begin with the first again after any other key", "[layer][flight]" ) {
	World();
	Space space;
	CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	CHECK( space.Pressed(Command::NEXT_VALUE) == "hull 100%" );
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == "shields 100%" );
	space.flight.Begin();
	CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	for(const Command &command : {Command::NEXT_THING, Command::WHERE})
	{
		space.Pressed(command);
		CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	}
}

TEST_CASE( "On arrival the game pauses until the player goes on, but not in its own tests", "[layer][flight]" ) {
	World();
	for(const bool canPause : {true, false})
	{
		Space space;
		if(!canPause)
			space.flight.NeverPause();
		space.engine.Place();
		space.player.SetSystemEntry(SystemEntry::HYPERDRIVE);
		space.player.Flagship()->Place();
		// At once, for with a jump drive the next jump of a route begins in the same frame.
		space.Frame();
		CHECK( space.engine.IsPaused() == canPause );
	}
}

TEST_CASE( "Back from another screen the system is said, but not if the game has just done so", "[layer][flight]" ) {
	World();
	Space space;
	space.flight.Open(false);
	space.flight.Open(true);
	CHECK( space.Frame() == "Here, Republic" );
	CHECK( space.Frame().empty() );
	space.flight.Open(false);
	space.player.SetSystem(*GameData::Systems().Get("There"));
	CHECK( space.Frame().empty() );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "What the game explains is said of the value that was said last", "[layer][flight]" ) {
	World();
	Space space;
	CHECK( space.Pressed(Command::EXPLAIN).empty() );
	space.Pressed(Command::NEXT_VALUE);
	CHECK( space.Pressed(Command::EXPLAIN) == "Total shield strength." );
}

TEST_CASE( "The comma says the target whenever no value comes before it", "[layer][flight]" ) {
	World();
	Space space;
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == "no target" );
	// One that is not around the ship, for it is in another system.
	const std::shared_ptr<Ship> target = space.Target();
	target->SetSystem(nullptr);
	space.Frame();
	const std::string text = space.Pressed(Command::PREVIOUS_VALUE);
	CHECK( text.starts_with("Quicksilver, Test") );
	CHECK( text.ends_with(", out of sight") );
	CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == text );
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == text );
}

TEST_CASE( "Who has died hears that once, and again at every key", "[layer][flight]" ) {
	World();
	Space space;
	const auto Dies = [&space] { return space.Frame().starts_with("You have died. "); };
	space.player.Flagship()->Destroy();
	CHECK( Dies() );
	CHECK( space.Frame().empty() );
	space.flight.Passed();
	CHECK( Dies() );
	CHECK( space.Pressed(Command::NEXT_VALUE).starts_with("You have died. ") );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "Each time that the ship comes to a stop is said, once", "[layer][flight]" ) {
	World();
	Space space;
	Ship &flagship = *space.player.Flagship();
	space.engine.GetAI().IssueMoveTarget(Point(), space.player.GetSystem());
	for(int i = 0; i < 2; ++i)
	{
		flagship.SetCommands(Command::STOP);
		CHECK( space.Frame() == "Stopped." );
		CHECK( space.Frame().empty() );
		flagship.SetCommands(Command());
		CHECK( space.Frame().empty() );
	}
}

TEST_CASE( "What was wrong before the landing is not said to be over after it", "[layer][flight]" ) {
	World();
	Space space;
	space.player.Flagship()->Disable();
	CHECK( space.Frame().ends_with("Your ship is disabled.") );
	space.player.SetPlanet(GameData::Planets().Get("Home"));
	CHECK( space.Frame().empty() );
	space.player.Flagship()->Recharge();
	space.player.SetPlanet(nullptr);
	CHECK( space.Frame().empty() );
}

TEST_CASE( "That the asteroid breaks is said, and not that another becomes the target", "[layer][flight]" ) {
	World();
	Space space;
	Ship &flagship = *space.player.Flagship();
	auto asteroid = std::make_shared<Minable>();
	const auto other = std::make_shared<Minable>();
	flagship.SetTargetAsteroid(asteroid);
	CHECK( space.Frame().empty() );
	flagship.SetTargetAsteroid(other);
	CHECK( space.Frame().empty() );
	flagship.SetTargetAsteroid(asteroid);
	space.Frame();
	asteroid.reset();
	CHECK( space.Frame() == "The asteroid breaks." );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "An asteroid that the ship is sent to is heard to break, also out of scanner range", "[layer][flight]" ) {
	World();
	Space space;
	auto asteroid = std::make_shared<Minable>();
	space.engine.GetAI().IssueAsteroidTarget(asteroid);
	CHECK( space.Frame().empty() );
	asteroid.reset();
	CHECK( space.Frame() == "The asteroid breaks." );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "After a landing the asteroids are others, and did not break", "[layer][flight]" ) {
	World();
	Space space;
	auto asteroid = std::make_shared<Minable>();
	space.player.Flagship()->SetTargetAsteroid(asteroid);
	space.Frame();
	space.player.SetPlanet(GameData::Planets().Get("Home"));
	space.Frame();
	asteroid.reset();
	space.player.SetPlanet(nullptr);
	CHECK( space.Frame().empty() );
}

TEST_CASE( "A secondary weapon is said when a key chooses it, and when its ammunition is gone", "[layer][flight]" ) {
	World();
	Space space;
	const auto Choose = [&space] {
		space.flight.Passed();
		space.player.SelectNextSecondary();
		return space.Frame();
	};
	CHECK( Choose() == "Launcher, 3" );
	const Outfit *missile = GameData::Outfits().Get("Missile");
	space.player.Flagship()->AddOutfit(missile, -1);
	CHECK( space.Frame().empty() );
	space.player.Flagship()->AddOutfit(missile, -2);
	CHECK( space.Frame() == "Launcher, 0" );
	CHECK( space.Frame().empty() );
	CHECK( Choose() == "No secondary weapon." );
}
// #endregion unit tests



} // test namespace
