/* Job.cpp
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

#include "Job.h"

#include "../DistanceMap.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Preferences.h"

#include <algorithm>

using namespace std;

using Place = Trail::Place;



Job::Job(const Mission &mission, const PlayerInfo &player, const DistanceMap &distance, const Wording::Words &words)
	: mission(mission), player(player), distance(distance), words(words)
{
}



bool Job::IsOpen(const Mission &mission)
{
	return mission.IsVisible() && !mission.IsFailed();
}



vector<Place> Job::Stops(const Mission &mission)
{
	vector<Place> stops;
	for(const Planet *stopover : mission.Stopovers())
		stops.push_back({stopover->GetSystem(), stopover, &mission});
	for(const auto *systems : {&mission.Waypoints(), &mission.MarkedSystems(), &mission.TrackedSystems()})
		for(const System *system : *systems)
			stops.push_back({system, nullptr, &mission});
	return stops;
}



string Job::Task(const Place &place) const
{
	const auto IsHere = [&place](const Planet *planet) {
		return place.planet ? planet == place.planet : planet->IsInSystem(place.system); };
	const string &name = mission.DisplayName();
	const string &destination = mission.Destination()->DisplayName();
	// Most of them name it: "Delivery to New Tibet".
	if(IsHere(mission.Destination()))
		return Wording::Together({name, name.find(destination) == string::npos ? destination : string(),
			mission.IsSatisfied(player) ? string() : words("layer: unfinished", {}), Deadline()});
	if(const auto stop = ranges::find_if(mission.Stopovers(), IsHere); stop != mission.Stopovers().end())
		return Wording::Together({name, words("layer: stop", {{"<planet>", (*stop)->DisplayName()}})});
	if(place.planet)
		return {};
	if(mission.Waypoints().contains(place.system))
		return Wording::Together({name, words("layer: fly through", {})});
	if(mission.MarkedSystems().contains(place.system) || mission.TrackedSystems().contains(place.system))
		return Wording::Together({name, words("layer: marked", {})});
	return {};
}



string Job::Deadline() const
{
	if(!mission.Deadline())
		return {};
	string days = words("layer: days left", {{"<number>", to_string(mission.Deadline() - player.GetDate())}});
	if(!Preferences::Has(Preferences::MAP_DEADLINE_BLINK_BY_DISTANCE)
			|| !distance.HasRoute(*mission.Destination()->GetSystem()))
		return days;
	// The game counts today as well, and not that a take-off takes a day.
	const int spare = player.RemainingDeadline(mission) - (player.GetPlanet() ? 2 : 1);
	return Wording::Together({days, spare < 0 ? words("layer: too late", {})
		: words("layer: to spare", {{"<number>", to_string(spare)}})});
}
