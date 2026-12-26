/* AccessReaders.cpp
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

#include "AccessReaders.h"

#include "AccessContext.h"

#include "../layer/Layer.h"
#include "../layer/Picture.h"
#include "../Panel.h"

#include <algorithm>

using namespace std;

namespace {
	string Joined(const vector<Picture::Text> &row)
	{
		string result;
		for(const Picture::Text &text : row)
			result += (result.empty() ? "" : ", ") + text.text;
		return result;
	}


	// Readers for screens without dedicated support: the generic screen text.
	class GenericReader : public AccessReader {
	public:
		using AccessReader::AccessReader;

		string Title() override
		{
			string id = panel.AccessibilityId();
			if(id == "GameLoadingPanel")
				return "Loading";
			if(id.empty())
				return "Window";
			// "MapDetailPanel" -> "Map detail".
			string result;
			for(char c : id.substr(0, id.size() - (id.ends_with("Panel") ? 5 : 0)))
			{
				if(isupper(static_cast<unsigned char>(c)) && !result.empty())
					result += ' ';
				result += result.empty() ? c : static_cast<char>(tolower(static_cast<unsigned char>(c)));
			}
			return result;
		}

		void OnOpen() override
		{
			string id = panel.AccessibilityId();
			// The loading screen says nothing new; the welcome text covers it.
			if(id == "GameLoadingPanel")
				return;
			const vector<string> lines = AccessText::Lines(panel);
			string text = Title();
			for(size_t i = 0; i < lines.size() && i < 6; ++i)
				text += ". " + lines[i];
			Say(text);
		}

		string Summary() override
		{
			const vector<string> lines = AccessText::Lines(panel);
			string text;
			for(size_t i = 0; i < lines.size() && i < 10; ++i)
				text += lines[i] + ". ";
			return text;
		}
	};


}



unique_ptr<AccessReader> CreateAccessReader(Panel &panel)
{
	string id = panel.AccessibilityId();
	if(unique_ptr<AccessReader> reader = CreateMapReader(panel, id))
		return reader;
	return make_unique<GenericReader>(panel);
}



Picture AccessText::Drawn(const Panel &panel)
{
	const Picture *drawn = Layer::Get().capture.Of(&panel);
	Picture picture = drawn ? *drawn : Picture();
	erase_if(picture.buttons, [](const Picture::Button &button) { return button.label.empty(); });
	erase_if(picture.texts, [](const Picture::Text &text) { return text.text.empty(); });
	return picture;
}



vector<string> AccessText::Lines(const Panel &panel)
{
	Picture picture = Drawn(panel);
	erase_if(picture.texts, [&picture](const Picture::Text &text)
		{ return ranges::count(picture.buttons, text.text, &Picture::Button::label); });
	vector<string> lines;
	for(const vector<Picture::Text> &row : Picture::Rows(picture.texts))
		lines.push_back(Joined(row));
	return lines;
}
