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

	// The next jump goes there. If that is another way than she had planned, her route is gone, but of a single jump
	// that says nothing new.
	string Jump(const System &system, PlayerInfo &player, const Wording::Words &words)
	{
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

	bool HasGun(const Ship &ship)
	{
		return ranges::any_of(ship.Weapons(), [](const Hardpoint &hardpoint) {
			return hardpoint.GetOutfit() && !hardpoint.IsSpecial(); });
	}

	// Whether the ship can do what only an order brings about, or else why not.
	string Refusal(const Thing &thing, const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const bool isTarget = thing.kind == Thing::Kind::ENEMY
			|| (thing.kind == Thing::Kind::ASTEROID && player.HasScanner(ScanType::ASTEROID));
		if(!Preferences::Has(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS))
			return words("layer: needs orders",
				{{"<setting>", Preferences::DisplayName(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS)}});
		if(isTarget && !HasGun(flagship))
			return words("layer: no weapon", {});
		if(thing.kind != Thing::Kind::BOX)
			return {};
		const Flotsam &box = *Find(engine.Boxes(), thing);
		return flagship.Cargo().Free() < box.UnitSize() ? words("layer: no room", {})
			: flagship.CanPickUp(box) ? string() : words("layer: not that one", {});
	}

	// What the game has no command for goes by an order.
	string Send(const Thing &thing, Engine &engine, PlayerInfo &player, const Wording::Words &words)
	{
		if(string refusal = Refusal(thing, engine, player, words); !refusal.empty())
			return refusal;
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
			if(player.CanScan(asteroid) & ScanType::ASTEROID)
			{
				flagship.SetTargetAsteroid(asteroid);
				ai.IssueAsteroidTarget(asteroid);
			}
			else
				ai.IssueMoveTarget(asteroid->Position(), player.GetSystem());
		}
		else
			ai.IssueMoveTarget(FindStellar(*player.GetSystem(), thing).Position(), player.GetSystem());
		return {};
	}

	// A ship that is disabled is boarded. One of the player's own is chosen, and from then on gets the orders to the
	// fleet.
	string Meet(const Thing &thing, Engine &engine, PlayerInfo &player, const Wording::Words &words)
	{
		const shared_ptr<Ship> ship = Find(engine.Ships(), thing);
		// An order to attack would put its own target back.
		engine.GetAI().ClearFlagshipTargetOrders();
		player.Flagship()->SetTargetShip(ship);
		if(!ship->IsDisabled() && !ship->IsYours())
			return {};
		const string &name = ship->GivenName().empty() ? ship->DisplayModelName() : ship->GivenName();
		if(!ship->IsDisabled())
		{
			player.SelectEscort(ship.get(), false);
			return words("layer: selected", {{"<name>", name}});
		}
		engine.GiveCommand(Command::BOARD);
		return words("layer: boards", {{"<name>", name}});
	}
}



string Order::Give(const Thing &thing, Engine &engine, PlayerInfo &player, const Wording::Words &words)
{
	if(thing.kind == Thing::Kind::OTHER || thing.kind == Thing::Kind::WRECK || thing.kind == Thing::Kind::OWN)
		return Meet(thing, engine, player, words);
	// Of the same order a second time the game would make none.
	engine.DisengageAutopilot();
	if(!thing.hasDistance)
	{
		engine.GiveCommand(Command::JUMP);
		return Jump(*static_cast<const System *>(thing.id), player, words);
	}
	if(thing.kind != Thing::Kind::PLANET && thing.kind != Thing::Kind::EXIT)
		return Send(thing, engine, player, words);
	player.Flagship()->SetTargetStellar(&FindStellar(*player.GetSystem(), thing));
	engine.GiveCommand(Command::LAND);
	return {};
}



bool Order::IsToHail(const Thing &thing, const PlayerInfo &player)
{
	const shared_ptr<const Ship> ship = player.Flagship()->GetTargetShip();
	return (thing.kind == Thing::Kind::OTHER || thing.kind == Thing::Kind::OWN) && ship && !ship->IsYours()
		&& !ship->IsDisabled();
}
