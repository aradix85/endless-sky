/* Channel.cpp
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

#include "Channel.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <stdexcept>
#include <thread>
#include <utility>

using namespace std;

namespace {
#ifdef _WIN32
	using Socket = SOCKET;
	void Close(Socket socket) { closesocket(socket); }
#else
	using Socket = int;
	constexpr Socket INVALID_SOCKET = -1;
	void Close(Socket socket) { close(socket); }
#endif

	string Receive(Socket from)
	{
		string text;
		char part[4096];
		for(int got; (got = recv(from, part, sizeof(part), 0)) > 0; )
			text.append(part, got);
		return text;
	}

	void Send(Socket to, const string &text)
	{
		for(size_t sent = 0; sent < text.size(); )
		{
			int went = send(to, text.data() + sent, static_cast<int>(text.size() - sent), 0);
			if(went <= 0)
				return;
			sent += went;
		}
	}
}



void Channel::Open(unsigned short port, function<string(const string &)> answer)
{
#ifdef _WIN32
	WSADATA data;
	if(WSAStartup(MAKEWORD(2, 2), &data))
		throw runtime_error("bridge: no network");
#endif
	Socket door = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	sockaddr_in here{};
	here.sin_family = AF_INET;
	here.sin_port = htons(port);
	here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if(::bind(door, reinterpret_cast<sockaddr *>(&here), sizeof(here)) || listen(door, 4))
		throw runtime_error("bridge: port " + to_string(port) + " is taken");

	thread([door, answer = std::move(answer)]
	{
		while(true)
		{
			Socket session = accept(door, nullptr, nullptr);
			if(session == INVALID_SOCKET)
				continue;
			Send(session, answer(Receive(session)));
			Close(session);
		}
	}).detach();
}
