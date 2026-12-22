/* Questions.cpp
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

#include "Questions.h"

#include "../accessibility/AccessCapture.h"
#include "../DataWriter.h"
#include "../Panel.h"
#include "../UI.h"

#include <algorithm>
#include <memory>

using namespace std;

namespace {
	// A token of a data file cannot hold a line break, nor both kinds of quotes.
	string Token(string text)
	{
		ranges::replace_if(text, [](unsigned char c) { return c < ' '; }, ' ');
		ranges::replace(text, '`', '\'');
		return text;
	}
}



string Questions::Screen(const UI &ui)
{
	DataWriter out;
	for(const shared_ptr<Panel> &panel : ui.Stack())
	{
		out.Write("panel", panel->AccessibilityId());
		out.BeginChild();
		for(const AccessCapture::Item &item : AccessCapture::Raw(panel.get()))
			out.Write("text", Token(item.text), item.x, item.y, item.brightness);
		for(const AccessCapture::Item &item : AccessCapture::Buttons(panel.get()))
			out.Write("button", Token(item.text), Token(string(1, item.key)), item.isActive ? 1 : 0);
		for(const auto &[name, value] : AccessCapture::Bars(panel.get()))
			out.Write("bar", name, value);
		out.EndChild();
	}
	return out.SaveToString();
}
