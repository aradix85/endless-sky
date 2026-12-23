/* ReadersMenu.cpp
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

// Readers for the main menu, pilot loading and new pilot scenarios.

#include "AccessReaders.h"

#include "AccessContext.h"
#include "AccessFormat.h"
#include "AccessInspector.h"

#include "../Account.h"
#include "../Information.h"
#include "../Planet.h"
#include "../PilotProfile.h"
#include "../PlayerInfo.h"
#include "../SavedGame.h"
#include "../Ship.h"
#include "../SDL.h"
#include "../StartConditions.h"
#include "../System.h"

using namespace std;

namespace {
	string PilotSummary(PlayerInfo &player)
	{
		if(!player.IsLoaded())
			return "No pilot loaded.";
		vector<string> parts;
		parts.push_back("Pilot " + player.FirstName() + " " + player.LastName());
		if(player.IsDead())
			parts.push_back("dead");
		if(player.Flagship())
			parts.push_back("flagship " + player.Flagship()->GivenName());
		if(player.GetPlanet())
			parts.push_back("on " + player.GetPlanet()->DisplayName());
		if(player.GetSystem())
			parts.push_back("in the " + player.GetSystem()->DisplayName() + " system");
		parts.push_back(player.GetDate().ToString());
		parts.push_back(AccessFormat::Credits(player.Accounts().Credits()));
		return AccessFormat::List(parts) + ".";
	}



	class MenuReader : public AccessReader {
	public:
		using AccessReader::AccessReader;

		string Title() override { return "Main menu"; }

		string Summary() override
		{
			string text = PilotSummary(Player());
			vector<string> keys = ButtonKeys();
			if(!keys.empty())
				text += " " + AccessFormat::List(keys) + ".";
			return text + " Up and Down arrows choose, Enter selects.";
		}

		vector<string> Keys() override
		{
			vector<string> keys = ButtonKeys();
			keys.push_back("Up and Down arrows move through these options and Enter selects one");
			keys.push_back("Space pauses the scrolling credits");
			return keys;
		}

		bool PreKey(int32_t key, uint16_t mod) override
		{
			// The game only uses Up and Down here to change the speed of the
			// scrolling credits; the menu options are more useful.
			if(mod & (KMOD_CTRL | KMOD_ALT | KMOD_SHIFT))
				return false;
			return NavigateButtons(key);
		}
	};



	class LoadReader : public AccessReader {
	public:
		LoadReader(Panel &panel) : AccessReader(panel), load(static_cast<LoadPanel &>(panel)) {}

		string Title() override { return "Load and save"; }

		string Summary() override
		{
			const auto &pilots = AccessInspector::Pilots(load);
			string text = AccessFormat::Plural(static_cast<int64_t>(pilots.size()), "pilot") + ". ";
			text += Selection(true);
			return text;
		}

		vector<string> Keys() override
		{
			return {"Left arrow: pilot list. Right arrow: saved games of the selected pilot",
				"Up and Down arrows choose", "L or E load the selected game", "N new pilot",
				"A add a snapshot of the current game", "D delete the selected pilot",
				"Shift R delete the selected snapshot", "G gamerules of the selected pilot",
				"O open the saves folder", "B or Escape go back"};
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_UP || key == SDLK_DOWN)
				Say(Selection(false));
			else if(key == SDLK_LEFT)
				Say("Pilots. " + Selection(false));
			else if(key == SDLK_RIGHT)
				Say("Saved games. " + Selection(false));
		}

		void BuildReview(vector<ReviewGroup> &groups) override
		{
			ReviewGroup pilots{"Pilots", {}};
			for(const auto &pilot : AccessInspector::Pilots(load))
			{
				string line = pilot->Identifier() + ", " + AccessFormat::Plural(
					static_cast<int64_t>(pilot->Files().size()), "saved game");
				if(pilot->IsLocked())
					line += ", locked";
				pilots.items.emplace_back(line);
			}
			groups.push_back(std::move(pilots));
			AddScreenText(groups);
		}

	private:
		string Selection(bool both)
		{
			const auto &pilot = AccessInspector::SelectedPilot(load);
			if(!pilot)
				return "No pilot selected. Press N to create a new pilot.";
			const auto &pilots = AccessInspector::Pilots(load);
			size_t index = 0;
			for(size_t i = 0; i < pilots.size(); ++i)
				if(pilots[i] == pilot)
					index = i;
			string pilotText = "Pilot " + pilot->Identifier() + ", " + to_string(index + 1) + " of "
				+ to_string(pilots.size()) + ", " + AccessFormat::Plural(static_cast<int64_t>(pilot->Files().size()),
					"saved game");
			if(pilot->IsLocked())
				pilotText += ", locked";
			string file = AccessInspector::SelectedFile(load);
			string fileText;
			if(!file.empty())
			{
				size_t pos = file.find('~') + 1;
				string name = file.size() > pos + 4 ? file.substr(pos, file.size() - 4 - pos) : file;
				const SavedGame &info = AccessInspector::LoadedInfo(load);
				const auto &files = pilot->Files();
				size_t fileIndex = 0;
				for(size_t i = 0; i < files.size(); ++i)
					if(files[i].first == file)
						fileIndex = i;
				fileText = "Save " + name + ", " + to_string(fileIndex + 1) + " of " + to_string(files.size());
				if(!info.IsEmpty())
				{
					fileText += ". " + info.Name() + ", " + info.GetDate() + ", " + info.Credits() + " credits";
					if(!info.GetPlanet().empty())
						fileText += ", on " + info.GetPlanet();
					if(!info.GetSystem().empty())
						fileText += ", in " + info.GetSystem();
					if(!info.ShipName().empty())
						fileText += ", flagship " + info.ShipName();
					if(!info.GetPlayTime().empty())
						fileText += ", played " + info.GetPlayTime();
				}
			}
			bool side = AccessInspector::SideHasFocus(load);
			if(both)
				return pilotText + ". " + fileText + (side ? ". Focus on pilot list." : ". Focus on saved games.");
			return side ? pilotText + (fileText.empty() ? "" : ". " + fileText) : (fileText.empty() ? "No saved games"
				: fileText);
		}

	private:
		LoadPanel &load;
	};



	class StartReader : public AccessReader {
	public:
		StartReader(Panel &panel) : AccessReader(panel), start(static_cast<StartConditionsPanel &>(panel)) {}

		string Title() override { return "New pilot: choose a starting scenario"; }

		string Summary() override
		{
			return Scenario();
		}

		vector<string> Keys() override
		{
			return {"Up and Down arrows or Page Up and Page Down choose a scenario",
				"Enter or S start with the selected scenario", "G gamerules", "B or Escape go back"};
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_UP || key == SDLK_DOWN || key == SDLK_PAGEUP || key == SDLK_PAGEDOWN)
				Later(1, [this]() { Say(Scenario()); });
		}

	private:
		string Scenario()
		{
			if(!AccessInspector::HasScenario(start))
				return "No scenarios available.";
			const Information &info = AccessInspector::ScenarioInfo(start);
			string text = info.GetString("name") + ", " + to_string(AccessInspector::ScenarioIndex(start) + 1)
				+ " of " + to_string(AccessInspector::ScenarioCount(start)) + ".";
			if(!info.HasCondition("unlocked start"))
				text += " Locked.";
			vector<string> parts;
			if(!info.GetString("planet").empty())
				parts.push_back("starts on " + info.GetString("planet"));
			if(!info.GetString("system").empty())
				parts.push_back("in the " + info.GetString("system") + " system");
			if(!info.GetString("date").empty())
				parts.push_back(info.GetString("date"));
			if(!info.GetString("credits").empty())
				parts.push_back(info.GetString("credits") + " credits");
			if(!info.GetString("debt").empty())
				parts.push_back("debt " + info.GetString("debt"));
			if(!parts.empty())
				text += " " + AccessFormat::Sentence(AccessFormat::List(parts)) + ".";
			string description = AccessInspector::ScenarioDescription(start);
			if(description.empty())
				description = info.GetString("description");
			if(!description.empty())
				text += " " + description;
			return text;
		}

	private:
		StartConditionsPanel &start;
	};
}



unique_ptr<AccessReader> CreateMenuReader(Panel &panel, const string &id)
{
	if(id == "MenuPanel")
		return make_unique<MenuReader>(panel);
	if(id == "LoadPanel")
		return make_unique<LoadReader>(panel);
	if(id == "StartConditionsPanel")
		return make_unique<StartReader>(panel);
	return nullptr;
}
