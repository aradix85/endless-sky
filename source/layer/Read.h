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

#include <vector>



// Makes of a picture what a reader goes through.
class Read {
public:
	// The texts as they stand on the screen: from top to bottom the rows, in each from left to right. The game draws
	// what belongs to one row at exactly the same height; what differs a little stands in another list beside it.
	static std::vector<std::vector<Picture::Text>> Rows(std::vector<Picture::Text> texts);
};
