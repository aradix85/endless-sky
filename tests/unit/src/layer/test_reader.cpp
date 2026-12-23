/* test_reader.cpp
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
#include "../../../../source/layer/Reader.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Point.h"
#include "screens.h"

#include <algorithm>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// What is said of a picture once it stands there.
std::string Shown(Reader &reader, const Picture &picture)
{
	const Read now(picture, Words);
	CHECK( reader.Step(now).empty() );
	return reader.Step(now);
}

// A screen with nothing on it but these buttons.
Read Buttons(const std::vector<std::string> &labels)
{
	Picture picture;
	for(const std::string &label : labels)
		picture.buttons.push_back({{}, label, label.front()});
	return {picture, Words};
}

// Go on to the last value.
std::string Last(Reader &reader, const Picture &picture)
{
	const Read now(picture, Words);
	std::string text;
	for(std::string next = reader.Value(now, true); !next.empty(); next = reader.Value(now, true))
		text = next;
	return text;
}

// Where that stands which was said last.
Point At(const Reader &reader, const Read &now)
{
	const Picture::Place *place = reader.Place(now);
	return place ? Point(place->x, place->y) : Point();
}

// A list with one row, the chosen one, and texts beside it. What is empty is not drawn.
Picture Goods(const std::string &name, const std::string &price, const std::string &hold,
	const std::string &beside = {}, const std::string &below = {})
{
	Picture picture;
	picture.texts = {{0., 0., 1., "Commodity"}, {100., 0., 1., "Price"}, {200., 0., 1., "In Hold"}, {0., 30., 1., name},
		{100., 30., 1., price}, {200., 30., 1., hold}, {400., 0., 1., beside}, {400., 90., 1., below}};
	erase_if(picture.texts, [](const Picture::Text &text) { return text.text.empty(); });
	picture.areas = {{{0., 20., 300., 1.}, "medium"}, {{0., 28., 300., 20.}, "faint"}};
	return picture;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "A screen says its name, its title and the chosen row, and then only what is new", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	CHECK( Shown(reader, Kept("settings", "opened")) == "Preferences. Settings. Display. Main zoom factor, 100" );
	CHECK( reader.Step(Read(Kept("settings", "opened"), Words)).empty() );
	CHECK( Shown(reader, Kept("settings", "down")) == "View zoom factor, 100" );
	CHECK( Shown(reader, Kept("settings 2", "opened")) == "Flagship Behavior. Control ship with mouse, off" );
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Audio. Music, 100 percent" );
}

TEST_CASE( "A screen that comes back says itself again, and the player is where she was", "[layer][reader]" ) {
	const Read volumes(Kept("volumes", "opened"), Words);
	Reader reader;
	reader.Open("Preferences");
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Preferences. Audio. Music, 100 percent" );
	reader.Go(volumes, true);
	reader.Open("Preferences");
	reader.Step(volumes);
	reader.Open("Preferences");
	CHECK( reader.Step(volumes) == "Preferences. Audio. UI, 100 percent" );
}

TEST_CASE( "A page that is not finished yet is not said", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("volumes", "opened"));
	Picture unfinished = Kept("settings", "opened");
	unfinished.areas.clear();
	CHECK( reader.Step(Read(unfinished, Words)).empty() );
	CHECK( Shown(reader, Kept("settings", "opened")) == "Settings. Display. Main zoom factor, 100" );
}

TEST_CASE( "Of an empty list only the title is said, and what is outside comes with the arrows", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture empty = Kept("plugins", "opened");
	erase_if(empty.areas, [](const Picture::Area &area) { return area.height == 20.; });
	CHECK( Shown(reader, empty) == "Preferences. Plugins. Installed Plugins:" );
	CHECK( reader.Go(Read(empty, Words), true) == "Master volume, 13 percent" );
	// The same bar is the last one here, but this is another page.
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Audio. Music, 100 percent" );
}

TEST_CASE( "A row that changes is said again, with what comes up beside it", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture picture = Kept("controls", "opened");
	Shown(reader, picture);
	for(Picture::Text &text : picture.texts)
		if(text.text == "W")
			text = {-31., text.y, text.brightness, "Up"};
	picture.texts.push_back({40., 157., 1., "(Unsaved control changes)"});
	CHECK( Shown(reader, picture) == "Forward thrust, Up. (Unsaved control changes)" );
	CHECK( Shown(reader, picture).empty() );
	const std::vector<Read::Value> values = Read(picture, Words).values;
	CHECK( std::ranges::count(values, "(Unsaved control changes)", &Read::Value::text) == 1 );
}

TEST_CASE( "A text that takes the place of another is not said by itself", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture picture = Kept("plugins", "opened");
	Shown(reader, picture);
	for(Picture::Text &text : picture.texts)
		if(text.text.starts_with("Version"))
			text.text = "Another description.";
	CHECK( Shown(reader, picture).empty() );
}

TEST_CASE( "What comes up with another row waits until it is asked for", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1"));
	CHECK( Shown(reader, Goods("Metal", "471", "4", "Sold here.")) == "Metal, Price 471, In Hold 4" );
	const Read full(Goods("Metal", "471", "4", "Sold here.", "You are full."), Words);
	CHECK( reader.Step(full) == "You are full." );
	const std::vector<std::string> values = {"Price 471", "In Hold 4", "Sold here.", "You are full.", ""};
	for(const std::string &value : values)
		CHECK( reader.Value(full, true) == value );
}

TEST_CASE( "The values are walked to the end, and back to the whole row", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("settings", "opened"));
	const Read settings(Kept("settings", "opened"), Words);
	CHECK( reader.Value(settings, false).empty() );
	CHECK( reader.Value(settings, true) == "100" );
	const std::string hint = "Additional info. Press 'x' over a setting to reset it to its default value.";
	CHECK( reader.Value(settings, true) == hint );
	CHECK( reader.Value(settings, true) == "Master volume, 13 percent" );
	CHECK( reader.Value(settings, true).empty() );
	CHECK( reader.Value(settings, false) == hint );
	CHECK( reader.Value(settings, false) == "100" );
	CHECK( reader.Value(settings, false) == "Main zoom factor, 100" );
	CHECK( reader.Value(settings, false).empty() );
	// The answers to the keys were all there is to say.
	CHECK( Shown(reader, Kept("settings", "opened")).empty() );
}

TEST_CASE( "A value of the row stays for the next one, also after one that has none", "[layer][reader]" ) {
	const Read food(Goods("Food", "307", "1"), Words);
	Reader reader;
	reader.Open("Trading");
	Shown(reader, Goods("Food", "307", "1"));
	reader.Value(food, true);
	CHECK( reader.Value(food, true) == "In Hold 1" );
	CHECK( Shown(reader, Goods("Metal", "471", "4")) == "Metal, In Hold 4" );
	CHECK( Shown(reader, Goods("Water", "20", "")) == "Water" );
	CHECK( Shown(reader, Goods("Food", "307", "1")) == "Food, In Hold 1" );
	// What a key changes is said whole, and so is the screen when it comes back.
	CHECK( Shown(reader, Goods("Food", "307", "2")) == "Food, Price 307, In Hold 2" );
	reader.Open("Trading");
	CHECK( reader.Step(Read(Goods("Food", "307", "2"), Words)) == "Trading. Commodity. Food, Price 307, In Hold 2" );
	// Back from where there is none is the whole row again, and then nothing stays.
	Shown(reader, Goods("Water", "20", ""));
	CHECK( reader.Value(Read(Goods("Water", "20", ""), Words), false) == "Water, Price 20" );
	CHECK( Shown(reader, Goods("Metal", "471", "4")) == "Metal, Price 471, In Hold 4" );
}

TEST_CASE( "What stands beside the list stays only if it is about the row", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1", "To eat."));
	CHECK( Last(reader, Goods("Food", "307", "1", "To eat.")) == "To eat." );
	CHECK( Shown(reader, Goods("Metal", "471", "4", "To build with.")) == "Metal, To build with." );
	CHECK( Shown(reader, Goods("Plastic", "422", "2", "To build with.")) == "Plastic, Price 422, In Hold 2" );
	CHECK( Shown(reader, Goods("Water", "20", "", "To drink.")) == "Water, To drink." );
	CHECK( Shown(reader, Goods("Metal", "471", "4")) == "Metal" );
}

TEST_CASE( "What a key has changed beside the list is not about the next row", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1", "free: 45"));
	CHECK( Last(reader, Goods("Food", "307", "1", "free: 45")) == "free: 45" );
	CHECK( Shown(reader, Goods("Food", "307", "2", "free: 44")) == "Food, Price 307, In Hold 2" );
	CHECK( Shown(reader, Goods("Metal", "471", "4", "free: 44")) == "Metal, Price 471, In Hold 4" );
}

TEST_CASE( "What was said last has its place, whether a row or a value", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1", "To eat."));
	const Read food(Goods("Food", "307", "1", "To eat."), Words);
	CHECK( At(reader, food) == Point(0., 30.) );
	reader.Value(food, true);
	CHECK( At(reader, food) == Point(100., 30.) );
	// Of another row that value is said with its name; but if it was the whole row, then that.
	CHECK( Shown(reader, Goods("Metal", "471", "4", "To eat.")) == "Metal, Price 471" );
	CHECK( At(reader, food) == Point(100., 30.) );
	reader.Value(food, true);
	reader.Value(food, true);
	CHECK( At(reader, food) == Point(400., 0.) );
	CHECK( Shown(reader, Goods("Food", "307", "1", "To eat.")) == "Food, Price 307, In Hold 1" );
	CHECK( At(reader, food) == Point(0., 30.) );
	// After semicolon that is the whole again.
	reader.Value(food, false);
	CHECK( At(reader, food) == Point(200., 30.) );
	reader.Where(food);
	CHECK( At(reader, food) == Point(0., 30.) );
	// A value that this one does not have: only the name was said.
	reader.Value(food, true);
	reader.Value(food, false);
	CHECK( Shown(reader, Goods("Water", "20", "", "To eat.")) == "Water" );
	CHECK( At(reader, Read(Goods("Water", "20", "", "To eat."), Words)) == Point(0., 30.) );
}

TEST_CASE( "A button and a value beside the buttons have their place as well", "[layer][reader]" ) {
	Reader menu;
	menu.Open("");
	const Read now(Kept("main menu", "opened"), Words);
	CHECK( menu.Place(now) == nullptr );
	Shown(menu, Kept("main menu", "opened"));
	CHECK( menu.Place(now) == &now.buttons.front().place );
	menu.Value(now, true);
	CHECK( menu.Place(now) == &now.values.front().place );
	menu.Go(now, true);
	CHECK( menu.Place(now) == &now.buttons[1].place );
}

TEST_CASE( "On another page no value stays, and the buttons are said whole", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("settings", "opened"));
	CHECK( reader.Value(Read(Kept("settings", "opened"), Words), true) == "100" );
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Audio. Music, 100 percent" );
	CHECK( Shown(reader, Kept("settings 2", "opened")) == "Settings. Flagship Behavior. Control ship with mouse, off" );
	CHECK( reader.Value(Read(Kept("settings 2", "opened"), Words), false).empty() );

	Reader rules;
	rules.Open("Game rules");
	Shown(rules, Kept("game rules", "opened"));
	const Read page(Kept("game rules", "opened"), Words);
	rules.Value(page, true);
	rules.Value(page, true);
	CHECK( Shown(rules, Kept("sets of rules", "opened")) == "Presets. Gamerule Presets: Default, in use" );

	Reader menu;
	menu.Open("");
	Shown(menu, Kept("main menu", "opened"));
	const Read now(Kept("main menu", "opened"), Words);
	CHECK( menu.Value(now, true) == "pilot: Rich Test" );
	CHECK( menu.Go(now, true) == "Manage Pilots..., M" );
	CHECK( Shown(menu, Kept("main menu", "opened")).empty() );
	CHECK( menu.Value(now, true) == "ship: Calico Doubt" );
	menu.Value(now, false);
	CHECK( menu.Value(now, false) == "Manage Pilots..., M" );
}

TEST_CASE( "Another chosen button is said", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Picture picture = Kept("sets of keys", "opened");
	CHECK( Shown(reader, picture) == "Select a saved controls profile: Default: Screen reader (WASD)" );
	picture.buttons[0].isChosen = false;
	picture.buttons[2].isChosen = true;
	CHECK( Shown(reader, picture) == "Delete, unavailable" );
	const std::string where = "Select a saved controls profile: Default: Screen reader (WASD). Load. Cancel. "
		"Delete, unavailable, chosen";
	CHECK( reader.Where(Read(picture, Words)) == where );
}

TEST_CASE( "Where the player is, with everything that can be done there", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("controls", "opened"));
	const std::string where = "Preferences. Controls. Keyboard Navigation. Key. Forward thrust, W. Controls, C. "
		"Settings, S. Plugins, P. Audio, A. Next, N. Previous, R, unavailable. Select Profile, E. Back to Menu..., B";
	CHECK( reader.Where(Read(Kept("controls", "opened"), Words)) == where );
}

TEST_CASE( "Bars and buttons are walked to both ends, and the ends are silent", "[layer][reader]" ) {
	const Read volumes(Kept("volumes", "opened"), Words);
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("volumes", "opened"));
	CHECK( reader.Go(volumes, false).empty() );
	CHECK( reader.Go(volumes, true) == "UI, 100 percent" );
	// The answer to the key was all there is to say.
	CHECK( Shown(reader, Kept("volumes", "opened")).empty() );
	for(std::size_t i = 0; i < volumes.bars.size(); ++i)
		reader.Go(volumes, true);
	CHECK( reader.At(volumes)->name == "volume" );
	CHECK( reader.Go(volumes, true).empty() );
	CHECK( reader.Go(volumes, false) == "Alerts, 100 percent" );
}

TEST_CASE( "The place is that of a button and not of its number", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Read before = Buttons({"New Pilot", "Quit"});
	CHECK( reader.At(before) == nullptr );
	CHECK( reader.Go(before, true) == "New Pilot, N" );
	CHECK( reader.At(before)->key == 'N' );
	// With another one before it, it is still the same button; and when it is gone there is none.
	CHECK( reader.At(Buttons({"Enter Ship", "New Pilot"}))->key == 'N' );
	CHECK( reader.At(Buttons({"Enter Ship", "Quit"})) == nullptr );
	CHECK( reader.Go(Buttons({"Enter Ship", "Quit"}), true) == "Enter Ship, E" );
	CHECK( reader.Go(Buttons({}), true).empty() );
}
// #endregion unit tests



} // test namespace
