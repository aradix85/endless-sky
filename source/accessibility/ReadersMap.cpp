/* ReadersMap.cpp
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

// The reader for the job board / missions map.

#include "AccessReaders.h"

#include "AccessContext.h"
#include "AccessFormat.h"
#include "AccessInspector.h"
#include "AccessMissions.h"

#include "../Mission.h"
#include "../PlayerInfo.h"
#include "../SDL.h"

#include <algorithm>
#include <utility>

using namespace std;

namespace {
	class MissionReader : public AccessReader {
	public:
		MissionReader(Panel &panel) : AccessReader(panel), missions(static_cast<MissionPanel &>(panel)) {}

		string Title() override { return "Missions"; }

		void OnOpen() override
		{
			const auto &available = AccessInspector::Available(missions);
			int accepted = 0;
			for(const Mission &mission : AccessInspector::Accepted(missions))
				accepted += mission.IsVisible();
			Say("Missions. " + AccessFormat::Plural(static_cast<int64_t>(available.size()), "job") + " available, "
				+ AccessFormat::Integer(accepted) + " accepted. " + Space() + " " + Current());
		}

		void OnReturn() override
		{
			Say("Missions. " + News() + Current());
		}

		string Summary() override
		{
			return Space() + " " + Current();
		}

		vector<string> Keys() override
		{
			return {"Left arrow: available jobs. Right arrow: your accepted missions",
				"Up and Down arrows choose a mission", "A accepts the selected job",
				"Shift A aborts the selected accepted mission", "M or Escape close",
				"Control plus Down arrow lists all jobs and missions; Control plus Space reads one in full"};
		}

		bool PreKey(int32_t key, uint16_t mod) override
		{
			const auto &available = AccessInspector::Available(missions);
			auto it = AccessInspector::AvailableIt(missions);
			if(key == 'a' && !(mod & KMOD_SHIFT) && it != available.end())
			{
				asked = it->DisplayName();
				before = available.size();
			}
			return false;
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT)
				Say(Current());
			else if(key == 'a' && !(mod & KMOD_SHIFT))
				Later(1, [this]() { Say(News() + Space() + " " + Current()); });
		}

		void BuildReview(vector<ReviewGroup> &groups) override
		{
			// First: the mission selected with the arrow keys, so that
			// Control+Space reads that one in full.
			ReviewGroup selected{"Selected mission", {}};
			selected.items.emplace_back([this]() { return Current(); });
			selected.items.back().detail = [this]() { return Current(); };
			groups.push_back(std::move(selected));
			ReviewGroup available{"Available jobs", {}};
			for(const Mission &mission : AccessInspector::Available(missions))
			{
				const Mission *m = &mission;
				available.items.emplace_back([this, m]() { return Describe(*m, true); });
				available.items.back().detail = [m]() { return AccessMissions::MissionSummary(*m, false); };
			}
			groups.push_back(std::move(available));
			ReviewGroup accepted{"Accepted missions", {}};
			for(const Mission &mission : AccessInspector::Accepted(missions))
				if(mission.IsVisible())
				{
					const Mission *m = &mission;
					accepted.items.emplace_back([this, m]() { return Describe(*m, false); });
					accepted.items.back().detail = [m]() { return AccessMissions::MissionSummary(*m); };
				}
			groups.push_back(std::move(accepted));
		}

	private:
		// The job that was just accepted: the game goes on to the next one by itself.
		string News()
		{
			if(asked.empty() || AccessInspector::Available(missions).size() >= before)
				return string();
			return "Accepted: " + exchange(asked, string()) + ". ";
		}

		string Space()
		{
			// In flight there is nothing to accept, and the ships carry the cargo themselves.
			if(!Player().GetPlanet())
				return string();
			return AccessFormat::Integer(Player().Cargo().Free()) + " tons of cargo space and "
				+ AccessFormat::Plural(Player().Cargo().BunksFree(), "bunk") + " free.";
		}

		string Describe(const Mission &mission, bool isAvailable)
		{
			string text = mission.DisplayName();
			if(isAvailable && !mission.CanAccept(Player()))
				text += ", cannot accept now";
			if(mission.Deadline())
				text += ", deadline " + mission.Deadline().ToString();
			if(mission.DisplayedPayment())
				text += ", pays " + AccessFormat::Credits(mission.DisplayedPayment());
			return text;
		}

		string Current()
		{
			const auto &available = AccessInspector::Available(missions);
			const auto &accepted = AccessInspector::Accepted(missions);
			auto availableIt = AccessInspector::AvailableIt(missions);
			auto acceptedIt = AccessInspector::AcceptedIt(missions);
			if(availableIt != available.end())
			{
				int index = 1 + static_cast<int>(distance(available.begin(), availableIt));
				string text = availableIt->DisplayName() + ", job " + to_string(index) + " of "
					+ to_string(available.size()) + ". ";
				if(AccessInspector::CanAccept(missions))
					text += "Press A to accept. ";
				else if(!availableIt->HasSpace(Player()))
					text += "Not enough cargo space or bunks to accept. ";
				else
					text += "Cannot be accepted now. ";
				return text + AccessMissions::MissionSummary(*availableIt, false);
			}
			if(acceptedIt != accepted.end())
			{
				int index = 1;
				int count = 0;
				for(auto it = accepted.begin(); it != accepted.end(); ++it)
					if(it->IsVisible())
					{
						++count;
						if(it == acceptedIt)
							index = count;
					}
				return acceptedIt->DisplayName() + ", accepted mission " + to_string(index) + " of "
					+ to_string(count) + ". " + AccessMissions::MissionSummary(*acceptedIt);
			}
			if(available.empty())
				return "No jobs are available here.";
			return "No mission selected. Use the arrow keys.";
		}

	private:
		MissionPanel &missions;
		string asked;
		size_t before = 0;
	};
}



unique_ptr<AccessReader> CreateMapReader(Panel &panel, const string &id)
{
	if(id == "MissionPanel")
		return make_unique<MissionReader>(panel);
	return nullptr;
}
