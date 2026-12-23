/* Reader.h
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

#include "Read.h"

#include <optional>
#include <string>
#include <vector>



// Follows one screen for as long as it is there. It finds what is new, so that this is said and nothing twice; and
// it keeps the place in the values, and in the things where the game has no list for the arrows.
class Reader {
public:
	// The screen comes on top, with this name; it may have been there before.
	void Open(const std::string &screen);
	// To be called with every picture of it. What there is to say now, as one text.
	std::string Step(const Read &now);
	// Where the player is, what is chosen, and what can be done here.
	std::string Where(const Read &now);

	// Go to the next thing or to the one before it. Its text, or nothing at the end.
	std::string Go(const Read &now, bool isForward);
	// The thing that this led to, or nothing.
	const Read::Thing *At(const Read &now) const;

	// Go to the next value of what is chosen and of the screen, or to the one before it. Its text, or nothing at the end;
	// before the first one comes the whole of what is chosen.
	std::string Value(const Read &now, bool isForward);

	// Where that stands which was said last: the value, or else what is chosen; or nothing.
	const Picture::Place *Place(const Read &now) const;


private:
	struct State {
		std::string page;
		std::string title;
		// The row that the game has chosen, or the thing in our list.
		std::string chosen;
		// The name of that row.
		std::string thing;
		std::string button;

		bool operator==(const State &) const = default;
	};


private:
	// What there is to say of the screen as it stands there now.
	State Now(const Read &now) const;
	// The value that is kept as it is among these, or the end.
	std::vector<Read::Value>::const_iterator Kept(const std::vector<Read::Value> &among) const;
	// What to say of the row that was chosen in place of another: with the value that is kept, only that one.
	std::string Other(const Read &now);


private:
	std::string name;
	bool isNew = false;
	// The name of the thing.
	std::string at;
	// The value that was said last. It stays when another row is chosen.
	std::optional<Read::Value> kept;
	// Not if the whole of what is chosen was said after it.
	bool isKeptLast = false;

	State said;
	// Those of the picture that was said.
	std::vector<Read::Value> values;
	// That of the picture before this one.
	State last;
};
