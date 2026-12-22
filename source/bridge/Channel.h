/* Channel.h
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

#include <functional>
#include <string>



// The way in for a program on this machine. Every connection carries one
// request: the other side sends it, closes its sending half, and gets one answer.
class Channel {
public:
	// Listen on the given port of this machine only, on a thread of its own.
	// The answer function is called on that thread, for one request at a time.
	static void Open(unsigned short port, std::function<std::string(const std::string &)> answer);
};
