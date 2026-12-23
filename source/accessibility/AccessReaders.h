/* AccessReaders.h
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

#include "AccessReader.h"
#include "../layer/Picture.h"

#include <memory>
#include <string>
#include <vector>

class Panel;



// Factories for the readers of each group of screens. Each returns nullptr if
// the panel is not one of its types.
std::unique_ptr<AccessReader> CreateShopReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreateMapReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreateInfoReader(Panel &panel, const std::string &id);

// Shared helpers for readers.
namespace AccessText {
	// What was drawn last on this panel; nothing if it was not drawn.
	Picture Drawn(const Panel &panel);
	// Its texts row by row, without those of the buttons.
	std::vector<std::string> Lines(const Panel &panel);
	// Lines of a long text, split at paragraph breaks.
	std::vector<std::string> Paragraphs(const std::string &text);
}
