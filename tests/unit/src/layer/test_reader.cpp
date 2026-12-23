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
#include "screens.h"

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
}

TEST_CASE( "A text that takes the place of another is not said by itself", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture picture = Kept("plugins", "opened");
	Shown(reader, picture);
	for(Picture::Text &text : picture.texts)
		if(text.isWrapped)
			text.text = "Another description.";
	CHECK( Shown(reader, picture).empty() );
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
	const std::string where = "Preferences. Controls. Keyboard Navigation. Key. Forward thrust, W. Press 'x' over "
		"controls to unbind them. Controls can share the same keybind. Controls, C. Settings, S. Plugins, P. Audio, A. "
		"Next, N. Previous, R, unavailable. Select Profile, E. Back to Menu..., B";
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
