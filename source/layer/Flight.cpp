/* Flight.cpp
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

#include "Flight.h"

#include "Around.h"
#include "../Engine.h"
#include "Order.h"
#include "../PlayerInfo.h"
#include "Pointer.h"
#include "../Ship.h"

#include <utility>

using namespace std;



void Flight::Press(const Command &command)
{
	pressed = command;
}



vector<string> Flight::Step(Engine &engine, PlayerInfo &player, UI &ui, bool isOnTop, const Wording::Words &words)
{
	const Command command = exchange(pressed, Command());
	if(!isOnTop || !player.Flagship() || player.GetPlanet())
	{
		lookout.Open();
		return {};
	}
	const vector<const void *> before = exchange(chosen, Around::Chosen(player));
	// What is chosen on arrival the hint tells.
	const bool isElsewhere = exchange(system, player.GetSystem()) != player.GetSystem();
	if(isElsewhere)
		lookout.Open();
	const bool isChosen = !isElsewhere && chosen != before;
	if(!command && !isChosen)
		return {};

	const vector<Thing> things = Around::Look(engine, player, words);
	vector<string> texts;
	if(command)
		texts.push_back(Follow(command, things, engine, player, ui, words));
	if(!isChosen)
		return texts;
	for(size_t i = 0; i < before.size(); ++i)
		if(chosen[i] && chosen[i] != before[i])
			texts.push_back(lookout.Follow(things, chosen[i], words));
	// A ship that is chosen no longer, and nothing in its place.
	if(texts.empty() && !chosen.front() && before.front())
		texts.push_back(words("layer: no target", {}));
	return texts;
}



string Flight::Follow(const Command &command, const vector<Thing> &things, Engine &engine, PlayerInfo &player, UI &ui,
	const Wording::Words &words)
{
	const Thing *thing = lookout.At(things);
	if(command.Has(Command::NEXT_KIND | Command::PREVIOUS_KIND))
		return lookout.Turn(things, command.Has(Command::NEXT_KIND), words);
	// Enter works on what was said last, so first there has to be something.
	if(!command.Has(Command::GO_THERE) || !thing)
		return lookout.Go(things, !command.Has(Command::PREVIOUS_THING), words);
	const string text = Order::Give(*thing, engine, player, words);
	if(Order::IsToHail(*thing, player))
		Pointer::Type(SDL_GetKeyFromName(Command::HAIL.KeyName().c_str()), ui);
	// She knows what was chosen for it.
	chosen = Around::Chosen(player);
	return text;
}
