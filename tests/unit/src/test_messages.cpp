/* test_messages.cpp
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
#include "../../../source/Messages.h"

// ... and any system includes needed for the test file.
#include "../../../source/GameData.h"
#include "../../../source/UniverseObjects.h"

#include <algorithm>
#include <string>
#include <thread>

namespace { // test namespace

// #region mock data
constexpr int MANY = 4000;
const Message::Category CATEGORY{};

void AddMany(const std::string &name)
{
	for(int i = 0; i < MANY; ++i)
		Messages::Add({name + std::to_string(i), &CATEGORY});
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The engine and the player's keys add messages at the same time", "[messages][log]" ) {
	// It holds what may be replaced in a text, and GameData keeps pointing at it.
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Messages::Reset();
	std::thread engine(AddMany, "engine ");
	AddMany("key ");
	engine.join();
	CHECK( Messages::GetLog().size() == 2 * MANY );
	CHECK( std::ranges::count_if(Messages::GetLog(), [](const auto &entry) {
		return entry.first.starts_with("key ");
	}) == MANY );
	Messages::Reset();
}
// #endregion unit tests



} // test namespace
