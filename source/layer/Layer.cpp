/* Layer.cpp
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

#include "Layer.h"

#include "../Command.h"
#include "Keys.h"

#include <string>

using namespace std;



Layer &Layer::Get()
{
	static Layer layer;
	return layer;
}



bool Layer::Press(SDL_Keycode key, bool isHeld, Place place)
{
	const Command command = place == Place::FIELD ? Command() : Keys::Ours(key);
	if(!command)
	{
		// Steering may not silence every warning.
		if(!Keys::IsAside(key) && (!isHeld || place != Place::FLIGHT))
			voice.Stop();
		return false;
	}

	if(!isHeld)
		voice.Key(command.Description());
	if(command.Has(Command::READ_BACK))
		voice.Back();
	else
		voice.Forward();
	return true;
}



void Layer::Step(bool isPaused, bool isFastForward)
{
	for(const string &text : events.Step(isPaused, isFastForward))
		voice.Say(text);
	voice.Step();
}
