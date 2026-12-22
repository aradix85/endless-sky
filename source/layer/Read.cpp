/* Read.cpp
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

#include "Read.h"

#include <algorithm>
#include <utility>

using namespace std;



vector<vector<Picture::Text>> Read::Rows(vector<Picture::Text> texts)
{
	ranges::stable_sort(texts, {}, [](const Picture::Text &text) { return pair(text.y, text.x); });
	vector<vector<Picture::Text>> rows;
	for(Picture::Text &text : texts)
	{
		if(rows.empty() || rows.back().front().y != text.y)
			rows.emplace_back();
		rows.back().push_back(std::move(text));
	}
	return rows;
}
