/* AccessMissions.cpp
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

#include "AccessMissions.h"

#include "AccessContext.h"
#include "AccessFormat.h"

#include "../Date.h"
#include "../DistanceMap.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../System.h"

#include <algorithm>
#include <set>
#include <vector>

using namespace std;

namespace {
	// "2 jumps north-west", "in this system", or "no known route, east".
	string TravelTo(const System *target, const DistanceMap &distance, const System *here)
	{
		if(!target || !here)
			return string();
		if(target == here)
			return "in this system";
		string direction = AccessFormat::CompassDirection(target->Position() - here->Position());
		if(!distance.HasRoute(*target))
			return "no known route, " + direction;
		return AccessFormat::Plural(distance.Days(*target), "jump") + " " + direction;
	}

	string SystemLabel(const System *system)
	{
		return system ? "the " + system->DisplayName() + " system" : string("an unknown system");
	}
}



// How a mission's destination lies compared with the player's other active
// missions: the same system, or on the way to one of them.
string AccessMissions::RouteRelation(const Mission &mission)
{
	PlayerInfo &player = AccessContext::Player();
	const System *here = player.GetSystem();
	const System *target = mission.Destination() ? mission.Destination()->GetSystem() : nullptr;
	if(!here || !target || target == here)
		return string();
	DistanceMap distance(player, here);
	if(!distance.HasRoute(*target))
		return string();
	vector<string> phrases;
	set<const System *> said;
	for(const Mission &other : player.Missions())
	{
		if(&other == &mission || !IsOpen(other) || !other.Destination())
			continue;
		const System *system = other.Destination()->GetSystem();
		if(!system || system == here || !said.insert(system).second || phrases.size() >= 2)
			continue;
		string otherName = other.DisplayName();
		if(system == target)
			phrases.push_back("same system as your mission " + otherName);
		else if(distance.HasRoute(*system))
		{
			vector<const System *> toOther = distance.Plan(*system);
			if(find(toOther.begin(), toOther.end(), target) != toOther.end())
				phrases.push_back("on the way to " + system->DisplayName() + ", for your mission " + otherName);
		}
	}
	return AccessFormat::List(phrases);
}



bool AccessMissions::IsOpen(const Mission &mission)
{
	return mission.IsVisible() && !mission.IsFailed();
}



string AccessMissions::MissionSummary(const Mission &mission, bool accepted)
{
	PlayerInfo &player = AccessContext::Player();
	const System *here = player.GetSystem();
	DistanceMap distance(player, here);
	vector<string> parts;
	const System *destination = mission.Destination() ? mission.Destination()->GetSystem() : nullptr;
	if(mission.Destination())
	{
		string where = "Destination " + mission.Destination()->DisplayName() + " in " + SystemLabel(destination);
		string travel = TravelTo(destination, distance, here);
		if(!travel.empty())
			where += ", " + travel;
		string relation = RouteRelation(mission);
		if(!relation.empty())
			where += ", " + relation;
		parts.push_back(where);
	}
	// Each stopover and waypoint still to visit, with where it is.
	for(const Planet *planet : mission.Stopovers())
		if(!mission.VisitedStopovers().contains(planet))
		{
			string where = "stopover " + planet->DisplayName() + " in " + SystemLabel(planet->GetSystem());
			string travel = TravelTo(planet->GetSystem(), distance, here);
			if(!travel.empty())
				where += ", " + travel;
			parts.push_back(where);
		}
	for(const System *system : mission.Waypoints())
		if(!mission.VisitedWaypoints().contains(system))
		{
			string where = "waypoint " + SystemLabel(system);
			string travel = TravelTo(system, distance, here);
			if(!travel.empty())
				where += ", " + travel;
			parts.push_back(where);
		}
	if(mission.Deadline())
	{
		int trip = -1;
		// Rough travel time: stopovers first (each takes a day for landing),
		// nearest first, then the destination, as the game estimates it.
		// Taking off takes a day too.
		if(!mission.IsFailed() && destination && distance.HasRoute(*destination))
		{
			int travel = player.GetPlanet() ? 1 : 0;
			bool known = true;
			const System *from = here;
			set<const System *> toVisit;
			for(const Planet *planet : mission.Stopovers())
				if(!mission.VisitedStopovers().contains(planet))
				{
					toVisit.insert(planet->GetSystem());
					++travel;
				}
			while(!toVisit.empty() && known)
			{
				DistanceMap step(player, from);
				const System *closest = nullptr;
				for(const System *system : toVisit)
					if(step.HasRoute(*system) && (!closest || step.Days(*system) < step.Days(*closest)))
						closest = system;
				if(!closest)
					known = false;
				else
				{
					travel += step.Days(*closest);
					from = closest;
					toVisit.erase(closest);
				}
			}
			if(known)
			{
				DistanceMap last(player, from);
				if(last.HasRoute(*destination))
					trip = travel + last.Days(*destination);
			}
		}
		parts.push_back(AccessFormat::Deadline(mission.Deadline().ToString(),
			mission.Deadline() - player.GetDate(), trip));
	}
	if(mission.CargoSize())
		parts.push_back(AccessFormat::Plural(mission.CargoSize(), "ton") + " of " + mission.Cargo());
	if(mission.Passengers())
		parts.push_back(AccessFormat::Plural(mission.Passengers(), "passenger"));
	if(mission.DisplayedPayment())
		parts.push_back("payment " + AccessFormat::Credits(mission.DisplayedPayment()));
	if(accepted && mission.IsFailed())
		parts.push_back("failed");
	else if(accepted && mission.IsSatisfied(player))
		parts.push_back("ready to complete");
	// For a job on offer: does it fit the trips already accepted?
	if(!accepted && destination && here)
	{
		string fit;
		int bestJumps = -1;
		for(const Mission &other : player.Missions())
		{
			if(!IsOpen(other) || !other.Destination() || !other.Destination()->GetSystem())
				continue;
			const System *target = other.Destination()->GetSystem();
			if(target == destination)
			{
				fit = "same system as your mission " + other.DisplayName();
				bestJumps = 0;
				break;
			}
			if(distance.HasRoute(*target))
			{
				vector<const System *> route = distance.Plan(*target);
				if(find(route.begin(), route.end(), destination) != route.end())
				{
					fit = "on the way to your mission " + other.DisplayName();
					bestJumps = 0;
					break;
				}
			}
			DistanceMap from(player, target);
			if(from.HasRoute(*destination) && (bestJumps < 0 || from.Days(*destination) < bestJumps))
			{
				bestJumps = from.Days(*destination);
				fit = AccessFormat::Plural(bestJumps, "jump") + " from the destination of your mission "
					+ other.DisplayName();
			}
		}
		if(!fit.empty())
			parts.push_back(fit);
	}
	// One sentence per fact: the parts contain commas themselves.
	string text;
	for(const string &part : parts)
		text += AccessFormat::Sentence(part) + ". ";
	text += mission.Description();
	return text;
}
