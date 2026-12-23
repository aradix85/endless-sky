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
#include "AccessFlight.h"
#include "AccessFormat.h"
#include "AccessKeys.h"

#include "../Command.h"
#include "../layer/Layer.h"
#include "../layer/Read.h"
#include "../Panel.h"
#include "../PlayerInfo.h"
#include "../Ship.h"
#include "../SDL.h"
#include "../System.h"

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


	// Flight (the main panel).
	class FlightReader : public AccessReader {
	public:
		using AccessReader::AccessReader;

		string Title() override
		{
			const System *system = Player().GetSystem();
			return system ? "Flying in " + system->DisplayName() : "Flight";
		}

		void OnOpen() override
		{
			Say(Title());
		}

		void OnReturn() override
		{
			Say(Title());
		}

		string Summary() override
		{
			return AccessFlight::Status();
		}

		vector<string> Keys() override
		{
			auto key = [](const Command &command)
			{
				return command.HasBinding() ? AccessFormat::FriendlyKey(command.KeyName()) : string("unassigned");
			};
			return {
				key(Command::FORWARD) + " thrust, " + key(Command::LEFT) + " and " + key(Command::RIGHT) + " turn, "
					+ key(Command::BACK) + " reverse or turn around",
				key(Command::AUTOSTEER) + " hold to steer toward your target",
				key(Command::LAND) + " land, repeat to choose another planet",
				key(Command::JUMP) + " hyperspace jump",
				key(Command::TARGET) + " next ship, " + key(Command::NEAREST) + " nearest hostile, "
					+ key(Command::NEAREST_ASTEROID) + " nearest asteroid",
				key(Command::PRIMARY) + " fire primary, " + key(Command::SECONDARY) + " fire secondary, "
					+ key(Command::SELECT) + " choose secondary weapon",
				key(Command::BOARD) + " board, " + key(Command::HAIL) + " hail, " + key(Command::SCAN) + " scan",
				key(Command::MAP) + " map, " + key(Command::INFO) + " player info, " + key(Command::MESSAGE_LOG)
					+ " message log",
				"Control plus L location, S status, T target, D destination, N nearby planets, H hostiles, "
					"F fleet, M missions, K cargo, G weapons, O motion, E messages, B beacon",
				"Control plus Up and Down arrows browse nearby objects; Control plus Left and Right change "
					"category; Control plus Enter selects the object"
			};
		}

		void BuildReview(vector<ReviewGroup> &groups) override
		{
			AccessFlight::BuildReview(groups);
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			// The game's escort group keys say nothing; the selection changes
			// in the next engine step, so speak a few frames later.
			if(key < '0' || key > '9' || (mod & KMOD_ALT))
				return;
			int group = key - '0';
			bool shift = mod & KMOD_SHIFT;
			bool control = mod & (KMOD_CTRL | KMOD_GUI);
			Later(3, [group, shift, control]() { AccessFlight::AnnounceGroup(group, shift, control); });
		}

		bool KeepReview() const override
		{
			return true;
		}
	};
}



unique_ptr<AccessReader> CreateAccessReader(Panel &panel)
{
	string id = panel.AccessibilityId();
	if(id == "MainPanel")
		return make_unique<FlightReader>(panel);
	for(auto factory : {CreateShopReader, CreateMapReader, CreateInfoReader})
	{
		unique_ptr<AccessReader> reader = factory(panel, id);
		if(reader)
			return reader;
	}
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
	for(const vector<Picture::Text> &row : Read::Rows(picture.texts))
		lines.push_back(Joined(row));
	return lines;
}



vector<string> AccessText::Paragraphs(const string &text)
{
	vector<string> result;
	string current;
	for(size_t i = 0; i < text.size(); ++i)
	{
		char c = text[i];
		if(c == '\n')
		{
			if(!current.empty() && current.find_first_not_of(" \t") != string::npos)
				result.push_back(AccessFormat::Clean(current));
			current.clear();
		}
		else
			current += c;
	}
	if(!current.empty() && current.find_first_not_of(" \t") != string::npos)
		result.push_back(AccessFormat::Clean(current));
	return result;
}
