/* AccessFormat.cpp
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

#include "AccessFormat.h"

#include <cmath>

using namespace std;



string AccessFormat::Integer(double value)
{
	long long rounded = llround(value);
	bool negative = rounded < 0;
	string digits = to_string(negative ? -rounded : rounded);
	string result;
	int count = 0;
	for(auto it = digits.rbegin(); it != digits.rend(); ++it)
	{
		if(count && count % 3 == 0)
			result.insert(result.begin(), ',');
		result.insert(result.begin(), *it);
		++count;
	}
	return negative ? "minus " + result : result;
}



string AccessFormat::Plural(int64_t count, const string &singular, const string &plural)
{
	return Integer(static_cast<double>(count)) + " "
		+ (count == 1 ? singular : (plural.empty() ? singular + "s" : plural));
}



string AccessFormat::TrimPeriod(const string &text)
{
	if(!text.empty() && text.back() == '.')
		return text.substr(0, text.size() - 1);
	return text;
}



string AccessFormat::Clean(const string &text)
{
	string result;
	result.reserve(text.size());
	bool space = false;
	for(size_t i = 0; i < text.size(); ++i)
	{
		unsigned char c = static_cast<unsigned char>(text[i]);
		// Treat tabs, newlines and other control characters as spaces.
		if(c <= ' ' || c == 127)
		{
			// A paragraph break becomes a sentence break so that screen
			// readers pause between paragraphs. Single line breaks inside a
			// sentence are just spaces.
			if(c == '\n' && !result.empty() && string(".:?!,").find(result.back()) == string::npos
					&& (i + 1 == text.size() || text[i + 1] == '\n'))
				result += '.';
			space = true;
			continue;
		}
		if(space && !result.empty())
			result += ' ';
		space = false;
		// Underscores and backticks are used as formatting markers.
		if(c == '_' || c == '`')
			continue;
		result += static_cast<char>(c);
	}
	return result;
}
