/* Read.h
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

#pragma once

#include "Picture.h"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>



// What a picture says to somebody who goes through it by ear.
class Read {
public:
	// Words of ours, by their name in the data file and with these places filled in; nothing if it has none.
	using Words = std::function<std::string(const std::string &name, const std::map<std::string, std::string> &places)>;

	// What the arrows go through on a screen where the game has no list for them.
	struct Thing {
		// This stays the same when the text changes, or when another one comes before it: the key of a button.
		std::string name;
		std::string text;
		// None for a bar.
		char key = '\0';
		bool isActive = true;
		// How full a bar is.
		double value = 0.;
		Picture::Place place = {};
	};

	// One thing to know: about what is chosen, or what else the screen shows. Each paragraph of its text is a line.
	struct Value {
		// The name of its column or its label, if it has one, and how many come before it that have the same.
		std::string name;
		std::size_t number = 0;
		bool isInRow = false;
		std::string text;
		Picture::Place place = {};
		// It is what the screen is about: the story so far, a question, the description of a planet.
		bool isAbout = false;
		// It stands outside the row, but is about what is chosen there.
		bool isOfRow = false;
		// A button of the screen, last of all: beside a list of the game the arrows do not come there.
		bool isButton = false;
		// It stands on a screen that lies under this one.
		bool isUnder = false;
	};


public:
	// The texts as they stand on the screen: from top to bottom the rows, in each from left to right. The game draws
	// what belongs to one row at exactly the same height; what differs a little stands in another list beside it.
	static std::vector<std::vector<Picture::Text>> Rows(std::vector<Picture::Text> texts);
	// As it is seen, with each paragraph on a line: an underscore only marks the letter after it. Between paragraphs
	// stands a blank line, and where there is none every line is one, unless it goes on with a small letter.
	static std::string Plain(const std::string &text);
	static std::vector<std::string> Paragraphs(const std::string &plain);
	// Signs that stand by themselves, or one between quotes, become their name: a screen reader leaves most of them out.
	static std::string Named(std::string text, const Words &words);
	// One text of all that is not empty: of things that stand by themselves, and of the parts of one thing.
	static std::string Sentences(const std::vector<std::string> &parts);
	static std::string Together(const std::vector<std::string> &parts);

	// Under it lie the others: the player sees them as well, and presses their buttons.
	Read(const Picture &picture, const Words &words, const std::vector<const Picture *> &under = {});
	// Something is so of the chosen row that is not drawn there.
	void AddToRow(const std::string &text);
	// The bars, or where there are none the buttons; but nothing where the game goes through them itself, in a dialog.
	std::span<const Thing> Things() const;


private:
	void AddList(const Picture &picture, const Picture::Area *chosen, const Picture::Area *line, const Words &words);
	void AddOthers(const Picture &picture, const Words &words);
	void AddRow(const Picture &picture, const Words &words);
	void AddField(const Picture &picture, const Picture::Area &field, const Words &words);
	void MarkAbout(const Picture::Area *chosen);
	void AddShip(const Picture::Sprite &ship, const Words &words);
	void AddThings(const Picture &picture, const Words &words);
	void AddUnder(Picture picture, const Words &words);


public:
	// The page of the screen that the player is on, if it has pages.
	std::string page;
	// What stands over the list that the chosen row is in, and the names of its other columns.
	std::string title;
	std::vector<std::string> columns;
	// The row that is chosen, or that none is; and what it begins with, which is its name, and where that stands.
	std::string row;
	std::string thing;
	Picture::Place place = {};
	// Whether the arrows go through a list of the game, what a click there does with the chosen row, and which lists stand
	// beside it.
	bool isList = false;
	std::vector<std::string> uses;
	std::vector<std::string> others;
	// The rows that are chosen in those, where the game tells what stands in them: they are seen as well.
	std::vector<std::string> aside;
	// What is typed so far, if the keys type something here, and the name of its last sign. Then the field is the row.
	std::optional<std::string> input;
	std::string sign;
	// The button that is chosen in a dialog, or nothing.
	std::string button;
	std::vector<Thing> bars;
	std::vector<Thing> buttons;
	// There is nothing on the screen itself but texts to read.
	bool isText = false;
	// First what else stands in the chosen row, then what the arrows, the title and the buttons do not say.
	std::vector<Value> values;
};
