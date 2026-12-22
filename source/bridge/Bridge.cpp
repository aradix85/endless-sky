/* Bridge.cpp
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

#include "Bridge.h"

#include "Channel.h"
#include "Questions.h"
#include "World.h"

#include "../Command.h"
#include "../DataFile.h"
#include "../DataNode.h"
#include "../Engine.h"
#include "../GameData.h"
#include "../MainPanel.h"
#include "../PlayerInfo.h"
#include "../SDL.h"
#include "../test/Test.h"
#include "../test/TestContext.h"
#include "../UI.h"

#include <chrono>
#include <cstdlib>
#include <exception>
#include <future>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>

using namespace std;

namespace {
	using Clock = chrono::steady_clock;

	// An action the game gets to later than this is refused: whoever asked for it
	// is looking at another situation by now.
	constexpr auto STALE = chrono::seconds(10);
	// After this the asker is told that the outcome is unknown.
	constexpr auto PATIENCE = chrono::seconds(120);
	// Frames between two steps of an action, so that each key has had its effect.
	constexpr int PACE = 5;

	class Request {
	public:
		string kind;
		string body;
		Clock::time_point arrived = Clock::now();
		promise<string> answer;
	};

	// Handed from the channel's thread to the main thread.
	mutex handover;
	shared_ptr<Request> waiting;

	// The action being carried out. Only the main thread touches these.
	shared_ptr<Request> action;
	Test test;
	TestContext context;
	int pause = 0;

	string Ask(const string &text)
	{
		auto request = make_shared<Request>();
		size_t end = text.find('\n');
		request->kind = text.substr(0, end);
		if(end != string::npos)
			request->body = text.substr(end + 1);
		future<string> answer = request->answer.get_future();
		{
			lock_guard<mutex> lock(handover);
			waiting = request;
		}
		if(answer.wait_for(PATIENCE) == future_status::ready)
			return answer.get();
		return "unknown: the game has not answered";
	}

	void Finish(const string &answer)
	{
		action->answer.set_value(answer);
		action.reset();
	}

	void Begin(const shared_ptr<Request> &request, PlayerInfo &player)
	{
		if(action || Clock::now() - request->arrived > STALE)
		{
			request->answer.set_value(action ? "refused: busy" : "refused: too late");
			return;
		}
		istringstream in(request->body);
		test = Test();
		for(const DataNode &node : DataFile(in))
			test.Load(node, &player.Conditions());
		context = TestContext(&test);
		action = request;
		pause = 0;
	}

	void Continue(PlayerInfo &player, UI &menuPanels, Engine *engine)
	{
		if(pause-- > 0)
			return;
		pause = PACE;
		try {
			Command command;
			test.Step(context, player, command);
			if(engine && menuPanels.IsEmpty())
				engine->GiveCommand(command);
			if(!context.CurrentTest())
			{
				// A test that is done closes the game; an action does not.
				SDL_FlushEvent(SDL_QUIT);
				Finish("ok");
			}
		}
		catch(const exception &problem)
		{
			Finish("error: "s + problem.what());
		}
	}

	string Answer(const Request &request, PlayerInfo &player, UI &ui, const Engine *engine)
	{
		size_t space = request.kind.find(' ');
		string kind = request.kind.substr(0, space);
		string argument = space == string::npos ? "" : request.kind.substr(space + 1);
		if(kind == "alive")
			return "ok "s + (!GameData::IsLoaded() ? "loading" : player.IsLoaded() ? "playing" : "no pilot");
		if(kind == "screen")
			return "ok\n" + Questions::Screen(ui);
		if(kind == "near" && engine)
			return "ok\n" + Questions::Near(player, *engine);
		if(kind == "world" && GameData::IsLoaded())
			return "ok\n" + World::Describe(player);
		if(kind == "value")
			return "ok " + to_string(as_const(player).Conditions().Get(argument));
		if(kind == "quit")
		{
			SDL_Event event{};
			event.type = SDL_QUIT;
			SDL_PushEvent(&event);
			return "ok";
		}
		return "error: cannot answer " + kind + " now";
	}
}



void Bridge::Step(PlayerInfo &player, UI &menuPanels, UI &gamePanels)
{
	static const char *port = getenv("ES_BRIDGE");
	if(!port)
		return;
	static bool isOpen = false;
	if(!isOpen)
	{
		Channel::Open(static_cast<unsigned short>(stoi(port)), Ask);
		isOpen = true;
	}

	shared_ptr<Request> request;
	{
		lock_guard<mutex> lock(handover);
		request.swap(waiting);
	}
	if(!request && !action)
		return;

	// Nothing may be read or changed while the engine is calculating.
	Engine *engine = nullptr;
	if(!gamePanels.IsEmpty())
	{
		engine = &static_cast<MainPanel *>(gamePanels.Root().get())->GetEngine();
		engine->Wait();
	}

	if(request && request->kind == "do")
		Begin(request, player);
	else if(request)
		request->answer.set_value(Answer(*request, player, menuPanels.IsEmpty() ? gamePanels : menuPanels,
			engine));
	if(action)
		Continue(player, menuPanels, engine);
}
