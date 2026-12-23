/* test_layer.cpp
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
#include "../../../../source/layer/Layer.h"

// ... and any system includes needed for the test file.
#include "controls.h"

#include <string>
#include <utility>

namespace { // test namespace

// #region mock data
// What reached NVDA. Its functions are given nothing that could hold this.
std::wstring &Reached()
{
	static std::wstring all;
	return all;
}

std::wstring Taken()
{
	return std::exchange(Reached(), {});
}

unsigned long Cancel()
{
	Reached() += L"stop. ";
	return 0;
}

unsigned long Speak(const wchar_t *text)
{
	Reached() += std::wstring(text) + L". ";
	return 0;
}

unsigned long Braille(const wchar_t * /* text */)
{
	return 0;
}

// What comes of a key, and that it is one of ours or one for the game.
std::wstring Pressed(Layer &layer, SDL_Keycode key, Layer::Place place = Layer::Place::SCREEN)
{
	const bool isOurs = layer.Press(key, false, place);
	return (isOurs ? L"ours: " : L"game: ") + Taken();
}

// The same of a key that goes on being held.
std::wstring Held(Layer &layer, SDL_Keycode key, Layer::Place place = Layer::Place::SCREEN)
{
	const bool isOurs = layer.Press(key, true, place);
	return (isOurs ? L"ours: " : L"game: ") + Taken();
}

void Begin(Layer &layer)
{
	LoadControls(SCREEN_READER);
	layer.voice.Through(Voice::Nvda{Cancel, Speak, Braille});
	for(const char *text : {"one", "two", "three"})
		layer.voice.Say(text);
	layer.voice.Step();
	Taken();
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The brackets read back and forward, as long as they are held", "[layer]" ) {
	Layer layer;
	Begin(layer);
	CHECK( Pressed(layer, '[') == L"ours: stop. three. " );
	CHECK( Held(layer, '[') == L"ours: stop. two. " );
	CHECK( Pressed(layer, ']') == L"ours: stop. three. " );
	CHECK( Pressed(layer, ']') == L"ours: " );
}

TEST_CASE( "What is typed into a field belongs to the field", "[layer]" ) {
	Layer layer;
	Begin(layer);
	CHECK( Pressed(layer, '[', Layer::Place::FIELD) == L"game: stop. " );
}

TEST_CASE( "Any other key goes to the game, stops what is being said and ends reading back", "[layer]" ) {
	Layer layer;
	Begin(layer);
	Pressed(layer, '[');
	Pressed(layer, '[');
	CHECK( Pressed(layer, SDLK_DOWN) == L"game: stop. " );
	CHECK( Pressed(layer, SDLK_DOWN, Layer::Place::FLIGHT) == L"game: stop. " );
	CHECK( Pressed(layer, '[') == L"ours: stop. three. " );
}

TEST_CASE( "Shift, the volume and a key that is held to steer let speech go on", "[layer]" ) {
	using enum Layer::Place;
	Layer layer;
	Begin(layer);
	CHECK( Pressed(layer, SDLK_LSHIFT) == L"game: " );
	CHECK( Pressed(layer, SDLK_VOLUMEUP) == L"game: " );
	CHECK( Pressed(layer, 'w', FLIGHT) == L"game: stop. " );
	CHECK( Held(layer, 'w', FLIGHT) == L"game: " );
	CHECK( Held(layer, 'w', SCREEN) == L"game: stop. " );
	CHECK( Held(layer, 'w', FIELD) == L"game: stop. " );
}
// #endregion unit tests



} // test namespace
