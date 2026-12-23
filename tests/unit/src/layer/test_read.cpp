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
#include "screens.h"

#include <algorithm>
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

// The title of the list with the chosen row, and that row.
std::string Chosen(const std::string &screen, const std::string &moment)
{
	const Read read(Kept(screen, moment), Words);
	return (read.title.empty() ? std::string() : read.title + " / ") + read.row;
}

std::vector<std::string> Said(const std::vector<Read::Thing> &things)
{
	std::vector<std::string> texts(things.size());
	std::ranges::transform(things, texts.begin(), &Read::Thing::text);
	return texts;
}

// A list of one row under a line, as the screens for the preferences draw it.
Picture List()
{
	Picture list;
	list.texts = {{5., 0., 1., "Fleet"}, {200., 0., 1., "Key"}, {5., 25., 1., "Hold _position"}, {205., 25., 1., "["}};
	list.areas = {{{0., 15., 240., 1.}, "medium"}, {{0., 23., 120., 20.}, "faint"}};
	return list;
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
		return std::ranges::count(Texts(Kept(screen, "opened").texts), row) == 1;
	};
	CHECK( Has("trading", {"Metal", "471", "(high)", "4", "[buy]", "[sell]", "1"}) );
	// At the other side of the screen the name of the system stands five points lower.
	CHECK( Has("flight", {"Navigation:"}) );
	// On the map another name stands one point lower.
	CHECK( Has("map of ships", {"Merak"}) );
}

TEST_CASE( "The chosen row is found in every list of the game", "[layer][read]" ) {
	struct Expected {
		std::string screen;
		std::string opened;
		std::string down;
	};
	const std::vector<Expected> lists = {
		{"controls", "Keyboard Navigation / Forward thrust, W", "Keyboard Navigation / Turn left, A"},
		{"settings", "Display / Main zoom factor, 100", "Display / View zoom factor, 100"},
		{"settings 2", "Flagship Behavior / Control ship with mouse, off",
			"Flagship Behavior / Control ship with orders, off"},
		{"game rules", "Depreciation Settings / Depreciative aging, true", "Depreciation Settings / Minimum value, 25%"},
		{"game rules 2", "System Settings / Universal ramscoop, true", "System Settings / Minimum arrival distance, (unset)"},
		{"plugins", "Installed Plugins: / Trial plugin 01, on", "Installed Plugins: / Trial plugin 02, on"},
		{"sets of rules", "Gamerule Presets: / Default, in use", "Gamerule Presets: / Default, in use"},
		{"sets of keys", "Select a saved controls profile: / Default: Screen reader (WASD)",
			"Select a saved controls profile: / Default: Classic (Arrow Keys)"},
		{"trading", "Commodity / Clothing, Price 182, (very low), Profit -5, [buy], [sell], In Hold 1",
			"Commodity / Metal, Price 471, (high), Profit 4, [buy], [sell], In Hold 1"},
		{"bank", "Type / Mortgage, Principal 474,668, Interest 0.400%, Term 356, Payment 2,503, [pay extra]",
			"Type / You qualify for a new loan of up to 1.981M credits., [apply]"},
		{"job board", "Missions available here: / Wanted interceptor near Rutilicus",
			"Missions available here: / Bulk delivery to Amazon"},
		{"new pilot", "Endless Sky", "Deep Desire"},
		{"boarding", "Blaster Turret, 50,000, 2 x 15", "Heavy Anti-Missile Turret, 37,500, 30"},
		{"conversation", "1:, \"Yes, my name's Captain Test.\"", "2:, \"Depends on what you want.\""},
	};
	for(const auto &[screen, opened, down] : lists)
	{
		CAPTURE( screen );
		CHECK( Chosen(screen, "opened") == opened );
		CHECK( Chosen(screen, "down") == down );
	}
}

TEST_CASE( "A list that has nothing chosen as it opens has after the first arrow", "[layer][read]" ) {
	const std::string ship = "ship / Calico Doubt, Star Barge, Rutilicus, shields 100%, hull 100%, fuel 300, crew 1";
	CHECK( Chosen("player information", "down") == ship );
	CHECK( Chosen("map of ships", "down") == "Shuttle, 338,000 credits, 500 shields / 600 hull, 1 ship parked" );
	const std::string outfit = "Energy Blaster, 16,000 credits, 5 tons of weapon space, 2 units in storage";
	CHECK( Chosen("map of outfits", "down") == outfit );
}

TEST_CASE( "A key that is a sign gets its name, and a colour behind it its meaning", "[layer][read]" ) {
	Picture list = List();
	CHECK( Read(list, Words).row == "Hold position, left bracket" );
	CHECK( Read(list, Words).title == "Fleet" );
	CHECK( Read(list, Words).columns == std::vector<std::string>{"Key"} );
	// Behind the key alone, it does not make another row the chosen one.
	list.areas.push_back({{190., 23., 50., 20.}, "warning conflict"});
	CHECK( Read(list, Words).row == "Hold position, left bracket, used more than once" );
	const std::string named = Read::Named("Press \"[\" or \"M\", not \"].\"", Words);
	CHECK( named == "Press \"left bracket\" or \"M\", not \"].\"" );
}

TEST_CASE( "A row that has scrolled out of a list is not its title", "[layer][read]" ) {
	Picture list = List();
	list.texts.push_back({5., 5., 1., "Out of sight", false, false});
	CHECK( Read(list, Words).title == "Fleet" );
	// The chosen one is on its way back, and passes behind the title.
	list.areas[1].y = -40.;
	list.texts[2].y = list.texts[3].y = -38.;
	list.texts[2].isInSight = list.texts[3].isInSight = false;
	CHECK( Read(list, Words).title == "Fleet" );
	CHECK( Read(list, Words).row == "Hold position, left bracket" );
}

TEST_CASE( "A screen says the page that is open, and a dialog the button that is chosen", "[layer][read]" ) {
	CHECK( Read(Kept("volumes", "opened"), Words).page == "Audio" );
	CHECK( Read(Kept("settings", "opened"), Words).page == "Settings" );
	CHECK( Read(Kept("trading", "opened"), Words).page.empty() );
	const Read dialog(Kept("sets of keys", "opened"), Words);
	CHECK( dialog.page.empty() );
	CHECK( dialog.button == "Load" );
	CHECK( Said(dialog.buttons) == std::vector<std::string>{"Load, chosen", "Cancel", "Delete, unavailable"} );
}

TEST_CASE( "A picture means something in the row that it stands in", "[layer][read]" ) {
	Picture list = List();
	list.sprites = {{{-20., 23., 20., 20.}, "ui/unchecked"}, {{-20., 43., 20., 20.}, "ui/checked"}};
	CHECK( Read(list, Words).row == "Hold position, left bracket, off" );
}

TEST_CASE( "The name of a bar stands over it", "[layer][read]" ) {
	const std::vector<std::string> bars = {"Music, 100 percent", "UI, 100 percent", "Anti-Missiles, 100 percent",
		"Weapons, 100 percent", "Engines, 100 percent", "Afterburners, 100 percent", "Hyperdrives, 100 percent",
		"Explosions, 100 percent", "Scans, 100 percent", "Environment, 100 percent", "Alerts, 100 percent",
		"Master volume, 13 percent"};
	const Read volumes(Kept("volumes", "opened"), Words);
	CHECK( volumes.row.empty() );
	CHECK( volumes.title.empty() );
	CHECK( Said(volumes.Things()) == bars );
}

TEST_CASE( "A button is said with its key, and that it does nothing now", "[layer][read]" ) {
	const std::vector<std::string> menu = {"Enter Ship, E", "Manage Pilots..., M", "Quit, Q", "Preferences..., P"};
	CHECK( Said(Read(Kept("main menu", "opened"), Words).Things()) == menu );
	const std::vector<std::string> settings = {"Controls, C", "Settings, S", "Plugins, P", "Audio, A", "Next, N",
		"Previous, R, unavailable", "Back to Menu..., B"};
	CHECK( Said(Read(Kept("settings", "opened"), Words).buttons) == settings );
}

TEST_CASE( "What is there to read is kept apart from the lists", "[layer][read]" ) {
	const std::string hint = "Press 'x' over a setting to reset it to its default value.";
	CHECK( Read(Kept("settings", "opened"), Words).prose == hint );
	const std::string description = "Version: 1.2 A plugin that does nothing, to have one on the screen.";
	CHECK( Read(Kept("plugins", "opened"), Words).prose == description );
}
// #endregion unit tests



} // test namespace
