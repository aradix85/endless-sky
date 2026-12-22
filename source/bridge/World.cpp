/* World.cpp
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

#include "World.h"

#include "Questions.h"

#include "../ConditionSet.h"
#include "../DataWriter.h"
#include "../Fleet.h"
#include "../GameData.h"
#include "../Government.h"
#include "../LocationFilter.h"
#include "../Mission.h"
#include "../Person.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Port.h"
#include "../Shop.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Trade.h"
#include "../Wormhole.h"

#include <map>
#include <set>
#include <utility>
#include <vector>

using namespace std;

namespace {
	const vector<pair<Mission::Location, string>> PLACES = {
		{Mission::SPACEPORT, "spaceport"},
		{Mission::LANDING, "landing"},
		{Mission::JOB, "job"},
		{Mission::ASSISTING, "assisting"},
		{Mission::BOARDING, "boarding"},
		{Mission::SHIPYARD, "shipyard"},
		{Mission::OUTFITTER, "outfitter"},
		{Mission::JOB_BOARD, "job board"},
		{Mission::ENTERING, "entering"},
		{Mission::TRANSITION, "transition"},
	};

	const vector<pair<int, string>> SERVICES = {
		{Port::ServicesType::Trading, "trading"},
		{Port::ServicesType::JobBoard, "job board"},
		{Port::ServicesType::Bank, "bank"},
		{Port::ServicesType::HireCrew, "hire crew"},
		{Port::ServicesType::OffersMissions, "missions"},
	};

	void Flag(DataWriter &out, bool isSet, const string &name)
	{
		if(isSet)
			out.Write(name);
	}

	// One line with a key and all the names, if there are any.
	void List(DataWriter &out, const string &key, const set<string> &names)
	{
		if(names.empty())
			return;
		out.WriteToken(key);
		for(const string &name : names)
			out.WriteToken(Questions::Token(name));
		out.Write();
	}

	set<string> Names(const set<const System *> &systems)
	{
		set<string> names;
		for(const System *system : systems)
			names.insert(system->TrueName());
		return names;
	}

	void Conditions(DataWriter &out, const string &key, const ConditionSet &conditions)
	{
		if(conditions.IsEmpty())
			return;
		out.Write(key);
		out.BeginChild();
		conditions.Save(out);
		out.EndChild();
	}
}



string World::Describe(const PlayerInfo &player)
{
	DataWriter out;

	map<const Fleet *, string> fleetNames;
	for(const auto &[name, fleet] : GameData::Fleets())
		fleetNames[&fleet] = name;

	for(const auto &[name, system] : GameData::Systems())
	{
		if(!system.IsValid())
			continue;
		out.Write("system", Questions::Token(name));
		out.BeginChild();
		out.Write("display name", Questions::Token(system.DisplayName()));
		out.Write("pos", system.Position().X(), system.Position().Y());
		if(system.GetGovernment())
			out.Write("government", system.GetGovernment()->TrueName());
		Flag(out, system.Hidden(), "hidden");
		Flag(out, system.Shrouded(), "shrouded");
		Flag(out, system.Inaccessible(), "inaccessible");
		Flag(out, player.HasSeen(system), "seen");
		Flag(out, player.HasVisited(system), "visited");
		List(out, "attributes", system.Attributes());
		List(out, "link", Names(system.Links()));
		List(out, "jump", Names(system.JumpNeighbors(System::DEFAULT_NEIGHBOR_DISTANCE)));
		out.Write("danger", system.Danger());
		for(const RandomEvent<Fleet> &fleet : system.Fleets())
			out.Write("fleet", fleetNames[fleet.Get()], fleet.Period());
		for(const auto &[person, details] : GameData::Persons())
			if(int frequency = details.Frequency(&system))
				out.Write("person", person, frequency);
		if(system.HasTrade())
			for(const Trade::Commodity &commodity : GameData::Commodities())
				out.Write("trade", commodity.name, system.Trade(commodity.name));
		for(const StellarObject &object : system.Objects())
			if(object.HasValidPlanet())
				Describe(out, *object.GetPlanet(), system);
		out.EndChild();
	}

	for(const auto &[name, mission] : GameData::Missions())
	{
		out.Write("mission", Questions::Token(name));
		out.BeginChild();
		out.Write("display name", Questions::Token(mission.DisplayName()));
		for(const auto &[location, place] : PLACES)
			Flag(out, mission.IsAtLocation(location), place);
		Conditions(out, "to offer", mission.toOffer);
		// What is offered in space or needs a ship has no planet to start on.
		set<string> planets;
		if(mission.source)
			planets.insert(mission.source->TrueName());
		else if(!mission.sourceFilter.IsEmpty())
			for(const auto &[planetName, planet] : GameData::Planets())
				if(planet.IsValid() && mission.sourceFilter.Matches(&planet))
					planets.insert(planetName);
		List(out, "source", planets);
		out.EndChild();
	}
	return out.SaveToString();
}



void World::Describe(DataWriter &out, const Planet &planet, const System &system)
{
	out.Write("planet", Questions::Token(planet.TrueName()));
	out.BeginChild();
	out.Write("display name", Questions::Token(planet.DisplayName()));
	out.Write("noun", planet.Noun());
	if(const Wormhole *wormhole = planet.GetWormhole())
	{
		out.Write("wormhole", wormhole->WormholeDestination(system).TrueName());
		Flag(out, wormhole->IsMappable(), "mappable");
	}
	if(planet.GetGovernment())
		out.Write("government", planet.GetGovernment()->TrueName());
	Flag(out, planet.IsInhabited(), "inhabited");
	List(out, "attributes", planet.Attributes());
	List(out, "requires", planet.RequiredAttributes());
	if(planet.RequiredReputation())
		out.Write("required reputation", planet.RequiredReputation());
	Conditions(out, "to land", planet.toLand);
	Conditions(out, "to know", planet.toKnow);
	set<string> services;
	for(const auto &[type, service] : SERVICES)
		if(planet.GetPort().HasService(type))
			services.insert(service);
	if(planet.GetPort().CanRecharge(Port::RechargeType::Fuel))
		services.insert("fuel");
	List(out, "services", services);
	set<string> shops;
	for(const Shop<Ship> *shop : planet.Shipyards())
		shops.insert(shop->Name());
	List(out, "shipyard", shops);
	shops.clear();
	for(const Shop<Outfit> *shop : planet.Outfitters())
		shops.insert(shop->Name());
	List(out, "outfitter", shops);
	out.EndChild();
}
