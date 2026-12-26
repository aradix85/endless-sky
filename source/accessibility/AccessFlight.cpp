/* AccessFlight.cpp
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

#include "AccessFlight.h"

#include "AccessAudio.h"
#include "AccessContext.h"
#include "AccessFormat.h"

#include "../DistanceMap.h"
#include "../FormationPattern.h"
#include "../Command.h"
#include "../Date.h"
#include "../Engine.h"
#include "../Government.h"
#include "../Hardpoint.h"
#include "../layer/Layer.h"
#include "../Minable.h"
#include "../Mission.h"
#include "../Outfit.h"
#include "../Personality.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Preferences.h"
#include "../Ship.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Weapon.h"
#include "../ship/ShipAICache.h"
#include "../text/Format.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>

using namespace std;

namespace {
	// Monitor state.
	const System *lastSystem = nullptr;
	bool motionAnnouncements = true;
	// Motion monitor state.
	string lastCompass;
	bool wasTurning = false;
	bool fullSpeedSaid = true;
	// Escorts chosen with Control+Shift+N; the game's Shift+N replaces the
	// selection with one ship, so the mod keeps the list it is building.
	vector<weak_ptr<Ship>> markedEscorts;
	// After a digit, frames until the engine has chosen the group.
	int groupFrames = 0;

	const Ship *lastFlagship = nullptr;
	weak_ptr<Ship> lastTargetShip;
	int inRangeState = -1;

	// Beacon.
	bool beaconOn = false;
	bool aimCues = true;
	int aimTimer = 0;
	bool aimActive = false;
	bool aimHelpSaid = false;
	// Whether "beacon silent, no target" was already said for this gap.
	bool beaconSilentSaid = false;
	int beaconTimer = 0;

	PlayerInfo &Player()
	{
		return AccessContext::Player();
	}

	double Speed(const Ship &ship)
	{
		// Velocities are per frame; the game runs at 60 frames per second.
		return ship.Velocity().Length() * 60.;
	}

	string Where(const Ship &flagship, const Point &position)
	{
		Point delta = position - flagship.Position();
		double degrees = AccessFormat::RelativeDegrees(flagship.Facing(), delta);
		return AccessFormat::Bearing(degrees) + ", " + AccessFormat::Distance(delta.Length());
	}

	bool IsFriendly(const Ship &ship)
	{
		return !ship.IsDisabled() && !ship.IsYours() && !ship.GetPersonality().IsEscort() && !ship.GetGovernment()->IsEnemy();
	}

	// Ships the player can see: in this system, and not cloaked (unless yours).
	vector<shared_ptr<Ship>> VisibleShips(const Engine &engine)
	{
		vector<shared_ptr<Ship>> result;
		const Ship *flagship = Player().Flagship();
		const System *system = Player().GetSystem();
		for(const shared_ptr<Ship> &ship : engine.Ships())
		{
			if(ship.get() == flagship || ship->GetSystem() != system || ship->IsDestroyed())
				continue;
			if(ship->IsCloaked() && !ship->IsYours())
				continue;
			if(!ship->IsTargetable() && !ship->IsYours() && !ship->IsDisabled())
				continue;
			result.push_back(ship);
		}
		return result;
	}

	// Speed of the flagship's forward guns, used to lead a moving target.
	double GunVelocity(const Ship &flagship)
	{
		double best = 0.;
		for(const Hardpoint &point : flagship.Weapons())
		{
			const Outfit *outfit = point.GetOutfit();
			if(point.IsTurret() || !outfit || !outfit->GetWeapon())
				continue;
			const Weapon &weapon = *outfit->GetWeapon();
			if(!weapon.Homing() && weapon.WeightedVelocity() > best)
				best = weapon.WeightedVelocity();
		}
		return best;
	}

	// Combat aim cues: with an enemy ship targeted near weapons range, a tick
	// panned to the side to turn toward, faster as the aim improves, and a
	// bright chirp while the guns (leading the target) are lined up.
	void UpdateAim(Ship &flagship)
	{
		aimActive = false;
		if(!aimCues || !AccessContext::AudioCues())
			return;
		shared_ptr<Ship> target = flagship.GetTargetShip();
		if(!target || target->GetSystem() != flagship.GetSystem() || !target->IsTargetable()
				|| !target->GetGovernment()->IsEnemy() || flagship.IsHyperspacing())
			return;
		double speed = GunVelocity(flagship);
		double range = flagship.GetAICache().GunRange();
		if(speed <= 0. || range <= 0.)
			return;
		Point delta = target->Position() - flagship.Position();
		double distance = delta.Length();
		if(distance > range * 1.5)
			return;
		// Lead the target: where it will be when a shot gets there.
		Point relativeVelocity = target->Velocity() - flagship.Velocity();
		Point aim = delta;
		for(int i = 0; i < 3; ++i)
			aim = delta + relativeVelocity * (aim.Length() / speed);
		double degrees = AccessFormat::RelativeDegrees(flagship.Facing(), aim);
		double tolerance = max(2., atan2(max(10., target->Radius() * .7), max(1., aim.Length())) * 180. / numbers::pi);
		if(fabs(degrees) > 60.)
			return;
		aimActive = true;
		if(!aimHelpSaid)
		{
			AccessContext::Say("Aim cues: the tick is on the side to turn toward and speeds up as you line up; "
				"the bright chirp means fire. Control+Shift+B turns them off.");
			aimHelpSaid = true;
		}
		// Coming onto the target chirps at once, so a fast turn does not skip it.
		static bool wasOnTarget = false;
		bool onTarget = fabs(degrees) <= tolerance;
		if(onTarget && !wasOnTarget)
			aimTimer = 0;
		wasOnTarget = onTarget;
		if(aimTimer > 0)
		{
			--aimTimer;
			return;
		}
		if(onTarget)
		{
			AccessAudio::Play(AccessAudio::Cue::ON_TARGET, 0., 1.);
			aimTimer = 9;
		}
		else
		{
			AccessAudio::Play(AccessAudio::Cue::AIM, degrees, 1.);
			aimTimer = 8 + static_cast<int>(28. * min(1., fabs(degrees) / 60.));
		}
	}

	void MonitorRange(Ship &flagship)
	{
		shared_ptr<Ship> target = flagship.GetTargetShip();
		if(target != lastTargetShip.lock())
		{
			lastTargetShip = target;
			inRangeState = -1;
		}
		if(!target || target->GetSystem() != flagship.GetSystem() || !target->IsTargetable()
				|| !target->GetGovernment()->IsEnemy())
		{
			inRangeState = -1;
			return;
		}
		double range = max(flagship.GetAICache().GunRange(), flagship.GetAICache().TurretRange());
		if(range <= 0.)
			return;
		double distance = target->Position().Distance(flagship.Position());
		int state = inRangeState;
		if(distance < range * .97)
			state = 1;
		else if(distance > range * 1.05)
			state = 0;
		if(state != inRangeState && inRangeState != -1)
		{
			if(state == 1)
			{
				if(AccessContext::AudioCues())
					AccessAudio::Play(AccessAudio::Cue::IN_RANGE);
				AccessContext::Say("Target in weapons range.");
			}
			else
				AccessContext::Say("Target out of range.");
		}
		else if(inRangeState == -1 && state != -1)
		{
			// First evaluation after selecting a target: silent.
		}
		inRangeState = state;
	}

	void UpdateBeacon(Ship &flagship)
	{
		if(!beaconOn || !AccessContext::AudioCues())
			return;
		if(beaconTimer > 0)
		{
			--beaconTimer;
			return;
		}
		Point position;
		bool found = false;
		shared_ptr<Ship> target = flagship.GetTargetShip();
		// The aim cues already point at an enemy target close by.
		if(aimActive)
			return;
		if(target && target->GetSystem() == flagship.GetSystem() && target->IsTargetable())
		{
			position = target->Position();
			found = true;
		}
		else if(flagship.GetTargetStellar())
		{
			position = flagship.GetTargetStellar()->Position();
			found = true;
		}
		else if(flagship.GetTargetAsteroid())
		{
			position = flagship.GetTargetAsteroid()->Position();
			found = true;
		}
		else if(flagship.GetTargetSystem() && flagship.GetSystem())
		{
			// Direction of the hyperspace link, far away.
			position = flagship.Position()
				+ (flagship.GetTargetSystem()->Position() - flagship.GetSystem()->Position()).Unit() * 100000.;
			found = true;
		}
		if(!found)
		{
			beaconTimer = 60;
			if(!beaconSilentSaid)
			{
				AccessContext::Say("Beacon silent: no target.");
				beaconSilentSaid = true;
			}
			return;
		}
		beaconSilentSaid = false;
		Point delta = position - flagship.Position();
		double distance = delta.Length();
		double degrees = AccessFormat::RelativeDegrees(flagship.Facing(), delta);
		double closeness = max(0., min(1., 1. - distance / 6000.));
		AccessAudio::Play(AccessAudio::Cue::BEACON, degrees, closeness);
		// Faster pings when close or when nearly lined up.
		int interval = 18 + static_cast<int>(42. * (1. - closeness));
		if(fabs(degrees) < 6.)
			interval = min(interval, 20);
		beaconTimer = interval;
	}

	vector<shared_ptr<Ship>> Selected()
	{
		vector<shared_ptr<Ship>> result;
		for(const weak_ptr<Ship> &weak : Player().SelectedEscorts())
			if(shared_ptr<Ship> ship = weak.lock())
				if(!ship->IsDestroyed())
					result.push_back(ship);
		return result;
	}

	string ShipNames(const vector<shared_ptr<Ship>> &ships)
	{
		vector<string> names;
		for(const shared_ptr<Ship> &ship : ships)
			names.push_back(ship->GivenName());
		return AccessFormat::List(names);
	}


	// Speak the compass direction while the player turns, the exact heading
	// when they let go, and when the ship reaches full speed.
	void MonitorMotion(Ship &flagship)
	{
		string compass = AccessFormat::CompassDirection(flagship.Facing().Unit());
		Command keys;
		keys.ReadKeyboard();
		// Shift with reverse is the autopilot stop, which turns the ship by itself.
		// Shift may be let go a moment before it, so remember the whole press.
		static bool stopPress = false;
		if(!keys.Has(Command::BACK))
			stopPress = false;
		else if(keys.Has(Command::SHIFT))
			stopPress = true;
		bool turning = keys.Has(Command::LEFT) || keys.Has(Command::RIGHT)
			|| (keys.Has(Command::BACK) && !stopPress);
		// Reverse is not a brake: without reverse thrusters it turns the ship
		// around. Explain that once, the first time it is used.
		static bool backHintSaid = false;
		if(keys.Has(Command::BACK) && !stopPress && !backHintSaid && !flagship.IsHyperspacing())
		{
			backHintSaid = true;
			const string back = AccessFormat::FriendlyKey(Command::BACK.KeyName());
			AccessContext::Say(back + (flagship.Attributes().Get("reverse thrust")
				? " fires your reverse thrusters, slowing you down or moving you backward."
				: " does not brake: it turns your ship to face against its motion. Then "
					+ AccessFormat::FriendlyKey(Command::FORWARD.KeyName()) + " slows you down. Shift+" + back
					+ " stops the ship by itself."));
		}
		double speed = Speed(flagship);
		double top = flagship.MaxVelocity() * 60.;
		bool jumping = flagship.IsEnteringHyperspace() || flagship.IsHyperspacing();
		if(motionAnnouncements && !jumping)
		{
			if(turning && compass != lastCompass && !lastCompass.empty())
				AccessContext::Say(compass);
			else if(!turning && wasTurning && !stopPress)
				AccessContext::Say("Facing " + compass + ", "
					+ to_string(static_cast<int>(lround(flagship.Facing().AbsDegrees()))) + " degrees.");
			if(top > 0. && speed >= top * .98 && !fullSpeedSaid)
			{
				AccessContext::Say("Full speed, " + AccessFormat::Integer(speed) + ".");
				fullSpeedSaid = true;
			}
		}
		if(top > 0. && speed < top * .9)
			fullSpeedSaid = false;
		if(jumping)
			fullSpeedSaid = true;
		lastCompass = compass;
		wasTurning = turning;
	}

	void Reset()
	{
		lastTargetShip.reset();
		inRangeState = -1;
		lastCompass.clear();
		wasTurning = false;
		fullSpeedSaid = true;
	}

	string Fraction(double value)
	{
		return AccessFormat::Percent(value);
	}
}



void AccessFlight::Step(Engine &engine, bool isActive)
{
	PlayerInfo &player = Player();
	Ship *flagship = player.Flagship();
	if(!player.IsLoaded() || !flagship || player.IsDead())
	{
		lastFlagship = nullptr;
		return;
	}
	if(flagship != lastFlagship || player.GetSystem() != lastSystem)
	{
		Reset();
		// Do not announce whatever happened to be targeted on arrival.
		lastTargetShip = flagship->GetTargetShip();
		lastSystem = player.GetSystem();
		lastFlagship = flagship;
	}
	// Only monitor while the player is actually flying.
	if(player.GetPlanet() || !isActive)
		return;
	if(groupFrames && !--groupFrames)
	{
		vector<shared_ptr<Ship>> selected = Selected();
		markedEscorts.assign(selected.begin(), selected.end());
	}

	MonitorRange(*flagship);
	UpdateAim(*flagship);
	UpdateBeacon(*flagship);
	MonitorMotion(*flagship);
}



void AccessFlight::SetAimCues(bool on)
{
	aimCues = on;
}



bool AccessFlight::AimCues()
{
	return aimCues;
}



void AccessFlight::SetMotionAnnouncements(bool on)
{
	motionAnnouncements = on;
}



bool AccessFlight::MotionAnnouncements()
{
	return motionAnnouncements;
}



string AccessFlight::Fleet()
{
	PlayerInfo &player = Player();
	if(!player.IsLoaded())
		return "No pilot is loaded.";
	const Ship *flagship = player.Flagship();
	vector<string> lines;
	int parked = 0;
	for(const shared_ptr<Ship> &ship : player.Ships())
	{
		if(ship->IsDestroyed())
			continue;
		if(ship->IsParked())
		{
			++parked;
			continue;
		}
		string line = ship->GivenName() + ", " + ship->DisplayModelName();
		if(ship.get() == flagship)
			line += ", flagship";
		else if(ship->GetFormationPattern())
			line += ", " + ship->GetFormationPattern()->TrueName() + " formation";
		vector<string> inGroups;
		for(int group = 0; group < 10; ++group)
			if(player.GetEscortGroup(group).contains(ship.get()))
				inGroups.push_back(to_string(group));
		if(!inGroups.empty())
			line += string(inGroups.size() == 1 ? ", group " : ", groups ") + AccessFormat::List(inGroups);
		line += ", shields " + Fraction(ship->ShieldFraction()) + ", hull " + Fraction(ship->HullFraction());
		if(ship->IsDisabled())
			line += ", disabled";
		if(ship->GetSystem() != player.GetSystem())
			line += ", in " + (ship->GetSystem() ? ship->GetSystem()->DisplayName() : string("another system"));
		else if(flagship && ship.get() != flagship && !player.GetPlanet() && ship->GetSystem() == flagship->GetSystem())
			line += ", " + Where(*flagship, ship->Position());
		lines.push_back(line);
	}
	string text = lines.empty() ? string("No active ships.")
		: AccessFormat::Plural(static_cast<int64_t>(lines.size()), "active ship") + ". "
			+ AccessFormat::List(lines) + ".";
	Engine *engine = AccessContext::GetEngine();
	if(engine && !player.GetPlanet())
	{
		int friendly = 0;
		for(const shared_ptr<Ship> &ship : VisibleShips(*engine))
			if(IsFriendly(*ship))
				++friendly;
		if(friendly)
			text += " " + AccessFormat::Plural(friendly, "other friendly ship") + " in sight.";
	}
	if(parked)
		text += " " + AccessFormat::Plural(parked, "parked ship") + ".";
	vector<shared_ptr<Ship>> selected = Selected();
	if(!selected.empty())
		text += " Selected for orders: " + ShipNames(selected) + ".";
	// Escort orders currently configured.
	text += " " + Preferences::DisplayName(Preferences::ESCORT_AMMO_USAGE) + ": "
		+ Preferences::DisplayValue(Preferences::ESCORT_AMMO_USAGE).first + ".";
	return text;
}



string AccessFlight::ToggleEscort()
{
	PlayerInfo &player = Player();
	Ship *flagship = player.Flagship();
	if(!player.IsLoaded() || !flagship || player.GetPlanet())
		return "Select escorts while flying.";
	shared_ptr<Ship> target = flagship->GetTargetShip();
	if(!target || !target->IsYours() || target.get() == flagship)
		return "First target one of your escorts with Shift+N.";
	// The list being built plus whatever the game has selected now.
	vector<shared_ptr<Ship>> list;
	auto add = [&list](const shared_ptr<Ship> &ship)
	{
		if(ship && !ship->IsDestroyed() && find(list.begin(), list.end(), ship) == list.end())
			list.push_back(ship);
	};
	bool wasMarked = false;
	for(const weak_ptr<Ship> &weak : markedEscorts)
		if(shared_ptr<Ship> ship = weak.lock())
		{
			wasMarked |= ship == target;
			add(ship);
		}
	for(const shared_ptr<Ship> &ship : Selected())
		add(ship);
	if(wasMarked)
		list.erase(remove(list.begin(), list.end(), target), list.end());
	else
		add(target);
	player.ClearSelectedEscorts();
	markedEscorts.clear();
	for(const shared_ptr<Ship> &ship : list)
	{
		player.SelectEscort(ship.get(), true);
		markedEscorts.push_back(ship);
	}
	return {};
}



string AccessFlight::ClearEscorts()
{
	PlayerInfo &player = Player();
	if(!player.IsLoaded() || !player.Flagship() || player.GetPlanet())
		return "Select escorts while flying.";
	markedEscorts.clear();
	if(player.SelectedEscorts().empty())
		return Layer::Words("layer: nothing", {});
	player.ClearSelectedEscorts();
	return {};
}



void AccessFlight::FollowGroup()
{
	groupFrames = 3;
}



namespace {
	bool BeaconHasTarget(const Ship &flagship)
	{
		shared_ptr<Ship> target = flagship.GetTargetShip();
		return (target && target->GetSystem() == flagship.GetSystem() && target->IsTargetable())
			|| flagship.GetTargetStellar() || flagship.GetTargetAsteroid()
			|| (flagship.GetTargetSystem() && flagship.GetSystem());
	}
}



string AccessFlight::ToggleBeacon()
{
	beaconOn = !beaconOn;
	beaconTimer = 0;
	beaconSilentSaid = false;
	if(beaconOn && !AccessAudio::IsAvailable())
		return "Beacon on, but the sound system could not be started, so no beeps can be played.";
	if(beaconOn && !AccessContext::AudioCues())
		return "Beacon on, but audio cues are turned off. Press Control+F10 to turn them on.";
	if(!beaconOn)
		return "Beacon off.";
	string text = "Beacon on. It beeps toward your target ship, landing target, asteroid or hyperspace "
		"destination. Higher pitch means ahead, lower means behind.";
	const Ship *flagship = Player().Flagship();
	if(flagship && !BeaconHasTarget(*flagship))
	{
		text += " There is no target yet, so it is silent: choose one with N, R, V, L, or a route on the map.";
		beaconSilentSaid = true;
	}
	return text;
}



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
string AccessFlight::RouteRelation(const Mission &mission)
{
	PlayerInfo &player = Player();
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



bool AccessFlight::IsOpen(const Mission &mission)
{
	return mission.IsVisible() && !mission.IsFailed();
}



string AccessFlight::MissionSummary(const Mission &mission, bool accepted)
{
	PlayerInfo &player = Player();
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
