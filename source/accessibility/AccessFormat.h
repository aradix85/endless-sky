/* AccessFormat.h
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

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Text formatting helpers for spoken output. Everything here is pure (no game
// state), so it is covered by unit tests.
namespace AccessFormat {
	// Rounded integer with thousands separators.
	std::string Integer(double value);
	// "1 ton" / "3 tons".
	std::string Plural(int64_t count, const std::string &singular, const std::string &plural = "");
	// Remove a trailing period.
	std::string TrimPeriod(const std::string &text);
	// One line without the game's marks for underlining: a break between paragraphs becomes a full stop.
	std::string Clean(const std::string &text);
}
