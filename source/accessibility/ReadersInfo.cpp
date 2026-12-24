/* ReadersInfo.cpp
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

// Readers for the logbook and boarding.

#include "AccessReaders.h"

#include "AccessContext.h"
#include "AccessFlight.h"
#include "AccessFormat.h"
#include "AccessInspector.h"

#include "../CaptureOdds.h"
#include "../CargoHold.h"
#include "../PlayerInfo.h"
#include "../SDL.h"
#include "../Ship.h"

#include <algorithm>

using namespace std;

namespace {
	class LogbookReader : public AccessReader {
	public:
		LogbookReader(Panel &panel) : AccessReader(panel), logbook(static_cast<LogbookPanel &>(panel)) {}

		string Title() override { return "Logbook"; }

		void OnOpen() override
		{
			Say("Logbook. " + PageSummary() + " Up and Down choose a date or category; Control plus Down arrow "
				"reads the entries.");
		}

		vector<string> Keys() override
		{
			return {"Up and Down arrows choose a date or category", "Page Up, Page Down, Home and End scroll",
				"Control plus arrows read the entries", "D or Escape close"};
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_UP || key == SDLK_DOWN)
				Later(1, [this]() { Say(PageSummary()); });
		}

		string Summary() override
		{
			return PageSummary();
		}

		// The entries themselves, not the screen text: the logbook's map would
		// otherwise fill the review with system names.
		void BuildReview(vector<ReviewGroup> &groups) override
		{
			ReviewGroup entries{PageName(), {}};
			for(const auto &[heading, text] : AccessInspector::LogbookPage(logbook))
				entries.items.emplace_back(heading + ": " + text);
			if(entries.items.empty())
				entries.items.emplace_back("No entries on this page.");
			groups.push_back(std::move(entries));
		}

	private:
		// Special pages repeat the category as the page name.
		string PageName()
		{
			const string selection = AccessInspector::LogbookSelection(logbook);
			size_t half = selection.size() / 2;
			if(selection.size() % 2 == 1 && selection.substr(0, half) == selection.substr(half + 1))
				return selection.substr(0, half);
			return selection;
		}

		string PageSummary()
		{
			vector<pair<string, string>> page = AccessInspector::LogbookPage(logbook);
			string text = PageName() + ", " + AccessFormat::Plural(static_cast<int64_t>(page.size()), "entry", "entries");
			if(!page.empty())
				text += ". " + page.front().first + ": " + page.front().second;
			if(!text.empty() && text.back() != '.')
				text += ".";
			if(page.size() > 1)
				text += " Control plus Down arrow for the other entries.";
			return text;
		}

	private:
		LogbookPanel &logbook;
	};



	class BoardingReader : public AccessReader {
	public:
		BoardingReader(Panel &panel) : AccessReader(panel), boarding(static_cast<BoardingPanel &>(panel)) {}

		string Title() override { return "Boarding"; }

		void OnOpen() override
		{
			lastMessages = AccessInspector::BoardingMessages(boarding);
			const shared_ptr<Ship> &victim = AccessInspector::Victim(boarding);
			string text = "Boarding";
			if(victim)
				text += " " + AccessFlight::DescribeShip(*victim, true);
			text += ". " + AccessFormat::Plural(AccessInspector::PlunderCount(boarding), "item") + " to plunder. "
				+ Selected() + " " + Options();
			Say(text);
		}

		void Step() override
		{
			const string &messages = AccessInspector::BoardingMessages(boarding);
			if(messages != lastMessages)
			{
				string added = messages.size() > lastMessages.size()
					&& messages.compare(0, lastMessages.size(), lastMessages) == 0
					? messages.substr(lastMessages.size()) : messages;
				lastMessages = messages;
				Say(added);
			}
			bool capturing = AccessInspector::IsCapturing(boarding);
			if(capturing != wasCapturing)
			{
				wasCapturing = capturing;
				if(capturing)
					Say("Capture attempt. " + Odds() + " " + Options());
			}
		}

		string Summary() override
		{
			return Selected() + " " + (AccessInspector::IsCapturing(boarding) ? Odds() + " " : string()) + Options();
		}

		vector<string> Keys() override
		{
			return {"Up and Down arrows choose an item, Page Up, Page Down, Home and End move faster",
				"T takes the selected item", "C attempts to capture the ship",
				"During a capture: A attacks, D defends", "X or D leaves when possible"};
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_UP || key == SDLK_DOWN || key == SDLK_PAGEUP || key == SDLK_PAGEDOWN || key == SDLK_HOME
					|| key == SDLK_END)
				Say(Selected());
			else if(key == 't')
				Later(1, [this]() { Say(Selected() + " " + AccessFormat::Integer(Player().Cargo().Free())
					+ " tons of cargo space free."); });
			else if(key == 'a' || key == 'd' || key == 'D')
				Later(1, [this]()
				{
					if(AccessInspector::IsCapturing(boarding))
						Say(Odds());
				});
		}

		void BuildReview(vector<ReviewGroup> &groups) override
		{
			ReviewGroup plunder{"Plunder", {}};
			int count = AccessInspector::PlunderCount(boarding);
			for(int i = 0; i < count; ++i)
				plunder.items.emplace_back(AccessInspector::PlunderLine(boarding, i));
			groups.push_back(std::move(plunder));
			AddScreenText(groups);
		}

	private:
		string Selected()
		{
			int index = AccessInspector::BoardingSelected(boarding);
			int count = AccessInspector::PlunderCount(boarding);
			if(index < 0 || index >= count)
				return "Nothing selected.";
			string text = AccessFormat::TrimPeriod(AccessInspector::PlunderLine(boarding, index)) + ". "
				+ to_string(index + 1) + " of " + to_string(count) + ".";
			if(!AccessInspector::CanTake(boarding))
				text += " " + AccessInspector::CannotTakeReason(boarding);
			return text;
		}

		string Odds()
		{
			const shared_ptr<Ship> &you = AccessInspector::You(boarding);
			const shared_ptr<Ship> &victim = AccessInspector::Victim(boarding);
			if(!you || !victim)
				return string();
			int yours = you->Crew();
			int theirs = victim->Crew();
			string text = "Your crew " + to_string(yours) + ", their crew " + to_string(theirs) + ".";
			double attack = AccessInspector::AttackOdds(boarding).Odds(yours, theirs);
			double defend = 1. - AccessInspector::DefenseOdds(boarding).Odds(theirs, yours);
			text += " Odds if you attack " + AccessFormat::Percent(attack) + ", if you defend "
				+ AccessFormat::Percent(defend) + ".";
			return text;
		}

		string Options()
		{
			vector<string> options;
			if(AccessInspector::CanTake(boarding))
				options.push_back("T take");
			if(AccessInspector::CanCapture(boarding))
				options.push_back("C capture");
			if(AccessInspector::CanAttack(boarding))
				options.push_back("A attack, D defend");
			if(AccessInspector::CanExit(boarding))
				options.push_back("X leave");
			return options.empty() ? string() : "Options: " + AccessFormat::List(options) + ".";
		}

	private:
		BoardingPanel &boarding;
		string lastMessages;
		bool wasCapturing = false;
	};
}



unique_ptr<AccessReader> CreateInfoReader(Panel &panel, const string &id)
{
	if(id == "LogbookPanel")
		return make_unique<LogbookReader>(panel);
	if(id == "BoardingPanel")
		return make_unique<BoardingReader>(panel);
	return nullptr;
}
