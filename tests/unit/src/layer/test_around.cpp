/* test_around.cpp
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
#include "../../../../source/layer/Around.h"

// ... and any system includes needed for the test file.
#include "pilot.h"
#include "saved.h"
#include "screens.h"

#include <algorithm>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// What is said of the only ship that flies along, in this system, and whether it has a place there; nothing if there is
// none.
std::string Along(const std::string &government, const std::string &personality, const std::string &category,
	const std::string &system = "Here", const std::string &more = {})
{
	Loaded loaded(Mission(Somebody("accompany", system, government, personality, category) + more));
	loaded.Place();
	const std::vector<Thing> things = Around::Look(loaded.engine, loaded.player, Words);
	const auto it = std::ranges::find(things, Thing::Kind::OWN, &Thing::kind);
	return it == things.end() ? std::string() : it->text + (it->hasDistance ? ", here" : ", elsewhere");
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Who flies along for a mission is told wherever that is", "[layer][around]" ) {
	World();
	CHECK( Along("Merchant", "escort", "Transport").starts_with("Abaddon, Raider, Merchant") );
	CHECK( Along("Merchant", "escort", "Transport").ends_with(", here") );
	CHECK( Along("Merchant", "escort", "Transport", "There").find(", in unexplored system, ") != std::string::npos );
	CHECK( Along("Merchant", "escort", "Transport", "There").ends_with(", elsewhere") );
	// The game counts all of the government of the player as well.
	CHECK( Along("Escort", "timid", "Transport", "There").ends_with(", elsewhere") );
	CHECK( Along("Merchant", "timid", "Transport").empty() );
}

TEST_CASE( "A fighter of a mission has no place in the list of the fleet", "[layer][around]" ) {
	World();
	CHECK( Along("Merchant", "escort", "Fighter") == "Abaddon, Raider, Merchant, here" );
	CHECK( Along("Merchant", "escort", "Fighter", "There").empty() );
}

TEST_CASE( "What is seen of a ship is told of every ship that is no wreck", "[layer][around]" ) {
	World();
	Loaded loaded(Mission(Somebody("accompany", "Here", "Merchant", "timid", "Transport")));
	loaded.Place();
	const auto Other = [&loaded] {
		const std::vector<Thing> things = Around::Look(loaded.engine, loaded.player, Words);
		const auto it = std::ranges::find(things, Thing::Kind::OTHER, &Thing::kind);
		return it == things.end() ? std::string() : it->text;
	};
	REQUIRE( Other() == "Abaddon, Raider, Merchant" );
	Ship &ship = *loaded.engine.Ships().back();
	ship.TakeDamage(DamageProfile(ship, *GameData::Outfits().Get("Turret")->GetWeapon(), 1.).CalculateDamage(), nullptr);
	CHECK( Other() == "Abaddon, Raider, Merchant, ionized" );
}
// #endregion unit tests



} // test namespace
