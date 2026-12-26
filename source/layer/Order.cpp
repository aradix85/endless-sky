/* Order.cpp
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

#include "Order.h"

#include "../AI.h"
#include "../CargoHold.h"
#include "../Command.h"
#include "../Engine.h"
#include "../Flotsam.h"
#include "../Hardpoint.h"
#include "../Minable.h"
#include "../PlayerInfo.h"
#include "../Preferences.h"
#include "../ScanType.h"
#include "../Ship.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Weapon.h"

#include <algorithm>
#include <list>
#include <memory>
#include <vector>

using namespace std;

namespace {
	// The orders of the game are for the ships that are selected. For as long as this lives that is the flagship alone.
	class Alone {
	public:
		explicit Alone(PlayerInfo &player);
		Alone(const Alone &) = delete;
		Alone(Alone &&) = delete;
		Alone &operator=(const Alone &) = delete;
		Alone &operator=(Alone &&) = delete;
		~Alone();

	private:
		PlayerInfo &player;
		vector<weak_ptr<Ship>> selected;
	};

	Alone::Alone(PlayerInfo &player)
		: player(player), selected(player.SelectedEscorts())
	{
		player.SelectEscort(player.Flagship(), false);
	}

	Alone::~Alone()
	{
		player.ClearSelectedEscorts();
		for(const weak_ptr<Ship> &ship : selected)
			player.SelectEscort(ship.lock().get(), true);
	}

	template<class Type>
	shared_ptr<Type> Find(const list<shared_ptr<Type>> &all, const Thing &thing)
	{
		return *ranges::find_if(all, [&thing](const shared_ptr<Type> &it) {
			const Body *body = it.get();
			return body == thing.id; });
	}

	const StellarObject &FindStellar(const System &system, const Thing &thing)
	{
		return *ranges::find_if(system.Objects(), [&thing](const StellarObject &object) {
			const Body *body = &object;
			return body == thing.id; });
	}

	// What the ship did by itself until now is over, and that needs no word where something else takes its place.
	void Steer(const Command &command, Engine &engine)
	{
		engine.DisengageAutopilot();
		engine.GiveCommand(command);
	}

	// The next jump goes there. If that is another way than she had planned, her route is gone, but of a single jump
	// that says nothing new.
	string Jump(const System &system, Engine &engine, PlayerInfo &player, const Wording::Words &words)
	{
		Ship &flagship = *player.Flagship();
		const System *target = flagship.GetTargetSystem();
		flagship.SetTargetSystem(&system);
		if(!flagship.JumpsRemaining(false))
		{
			flagship.SetTargetSystem(target);
			return words("layer: no jump", {});
		}
		Steer(Command::JUMP, engine);
		vector<const System *> &plan = player.TravelPlan();
		if(!plan.empty() && plan.back() == &system)
			return {};
		string gone;
		if(plan.size() > 1 || (!plan.empty() && player.TravelDestination()))
		{
			const System &end = *plan.front();
			const string name = player.KnowsName(end) ? end.DisplayName() : words("layer: unknown system", {});
			gone = words("layer: route gone", {{"<system>", name}});
		}
		plan = {&system};
		player.SetTravelDestination(nullptr);
		return gone;
	}

	// By itself a ship fires at an asteroid only what takes no ammunition, and not all of that does it harm.
	bool CanMine(const Weapon &weapon)
	{
		return !weapon.Icon() && !weapon.Ammo() && weapon.MinableDamage() + weapon.RelativeMinableDamage() > 0.;
	}

	bool HasGun(const Ship &ship, Thing::Kind target)
	{
		return ranges::any_of(ship.Weapons(), [target](const Hardpoint &hardpoint) {
			return hardpoint.GetOutfit() && !hardpoint.IsSpecial()
				&& (target != Thing::Kind::ASTEROID || CanMine(*hardpoint.GetWeapon())); });
	}

	string Needs(const string &setting, const Wording::Words &words)
	{
		return words("layer: needs setting", {{"<setting>", Preferences::DisplayName(setting)}});
	}

	// Whether the ship can do what only an order brings about, or else why not.
	string Refusal(const Thing &thing, const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const bool isToShoot = thing.kind == Thing::Kind::ENEMY || thing.kind == Thing::Kind::ASTEROID;
		if(!Preferences::Has(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS))
			return Needs(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS, words);
		if(thing.kind == Thing::Kind::ASTEROID && !player.HasScanner(ScanType::ASTEROID))
			return words("layer: no scanner", {});
		if(isToShoot && !HasGun(flagship, thing.kind))
			return words("layer: no weapon", {});
		if(isToShoot && Preferences::GetAutoFire() == Preferences::AutoFire::OFF)
			return Needs(Preferences::AUTO_FIRE, words);
		if(thing.kind != Thing::Kind::BOX)
			return {};
		const Flotsam &box = *Find(engine.Boxes(), thing);
		return flagship.Cargo().Free() < box.UnitSize() ? words("layer: no room", {})
			: flagship.CanPickUp(box) ? string() : words("layer: not that one", {});
	}

	// What the game has no command for goes by an order.
	string Send(const Thing &thing, Engine &engine, PlayerInfo &player, const Wording::Words &words)
	{
		string refusal = Refusal(thing, engine, player, words);
		if(!refusal.empty())
			return refusal;

		// Of the same order a second time the game would make none.
		engine.DisengageAutopilot();
		Ship &flagship = *player.Flagship();
		AI &ai = engine.GetAI();
		const Alone alone(player);
		if(thing.kind == Thing::Kind::ENEMY)
		{
			const shared_ptr<Ship> enemy = Find(engine.Ships(), thing);
			flagship.SetTargetShip(enemy);
			ai.IssueShipTarget(enemy);
		}
		else if(thing.kind == Thing::Kind::BOX)
		{
			flagship.SetTargetFlotsam(Find(engine.Boxes(), thing));
			ai.IssueHarvest();
		}
		else if(thing.kind == Thing::Kind::ASTEROID)
		{
			const shared_ptr<Minable> asteroid = Find(engine.Minables(), thing);
			// Out of range of the scanner nobody knows what it is, so then the game chooses it on the way.
			flagship.SetTargetAsteroid(player.CanScan(asteroid) & ScanType::ASTEROID ? asteroid : nullptr);
			ai.IssueAsteroidTarget(asteroid);
			// It breaks all the same, and others may pick up what comes out.
			if(!flagship.Cargo().Free())
				return words("layer: no room", {});
		}
		else
			ai.IssueMoveTarget(FindStellar(*player.GetSystem(), thing).Position(), player.GetSystem());
		return {};
	}

	// A ship that is disabled is boarded, and a friend is hailed. One of the player's own is chosen, and from then on
	// gets the orders to the fleet.
	void Meet(const Thing &thing, Engine &engine, PlayerInfo &player, Command &show)
	{
		const shared_ptr<Ship> ship = Find(engine.Ships(), thing);
		player.Flagship()->SetTargetShip(ship);
		if(ship->IsDisabled())
		{
			Steer(Command::BOARD, engine);
			return;
		}
		// An order to attack would put its own target back.
		engine.GetAI().ClearFlagshipTargetOrders();
		if(ship->IsYours())
			player.SelectEscort(ship.get(), false);
		else
			show = Command::HAIL;
	}
}



string Order::Give(const Thing &thing, Engine &engine, PlayerInfo &player, Command &show, const Wording::Words &words)
{
	switch(thing.kind)
	{
	case Thing::Kind::OTHER:
	case Thing::Kind::WRECK:
	case Thing::Kind::OWN:
		Meet(thing, engine, player, show);
		return {};
	case Thing::Kind::EXIT:
		if(!thing.hasDistance)
			return Jump(*static_cast<const System *>(thing.id), engine, player, words);
		[[fallthrough]];
	case Thing::Kind::PLANET:
		player.Flagship()->SetTargetStellar(&FindStellar(*player.GetSystem(), thing));
		Steer(Command::LAND, engine);
		return {};
	default:
		return Send(thing, engine, player, words);
	}
}
