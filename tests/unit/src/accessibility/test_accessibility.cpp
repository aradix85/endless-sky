/* test_accessibility.cpp
Copyright (c) 2026 by the Endless Sky Accessibility contributors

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

#include "../../../../source/accessibility/AccessFormat.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region unit tests
TEST_CASE( "Number formatting for speech", "[accessibility][format]" ) {
	CHECK( AccessFormat::Integer(0.) == "0" );
	CHECK( AccessFormat::Integer(999.) == "999" );
	CHECK( AccessFormat::Integer(1000.) == "1,000" );
	CHECK( AccessFormat::Integer(1234567.4) == "1,234,567" );
	CHECK( AccessFormat::Integer(-2500.) == "minus 2,500" );
	CHECK( AccessFormat::Plural(1, "ton") == "1 ton" );
	CHECK( AccessFormat::Plural(3, "ton") == "3 tons" );
	CHECK( AccessFormat::Plural(2, "body", "bodies") == "2 bodies" );
}

TEST_CASE( "A period at the end", "[accessibility][format]" ) {
	CHECK( AccessFormat::TrimPeriod("Done.") == "Done" );
}

TEST_CASE( "Speech text cleaning", "[accessibility][format]" ) {
	CHECK( AccessFormat::Clean("  Hello   world  ") == "Hello world" );
	CHECK( AccessFormat::Clean("Line one\n\nLine two") == "Line one. Line two" );
	CHECK( AccessFormat::Clean("Tab\tseparated") == "Tab separated" );
	CHECK( AccessFormat::Clean("_underlined_ text") == "underlined text" );
	CHECK( AccessFormat::Clean("") == "" );
}
// #endregion unit tests



} // test namespace
