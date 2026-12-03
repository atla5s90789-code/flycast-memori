/*
	Memory search (pencarian memori) for Flycast.

	This file is part of Flycast and is distributed under the terms of the
	GNU General Public License version 2 or later.
*/
#include "memsearch.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>

MemorySearch memorySearch;

u32 MemorySearch::width(ValueType type)
{
	switch (type)
	{
	case ValueType::U8:
		return 1;
	case ValueType::U16:
		return 2;
	default:
		return 4;
	}
}

u32 MemorySearch::read(const u8 *ram, u32 address) const
{
	u32 v = 0;
	memcpy(&v, ram + address, width(valueType));
	return v;
}

void MemorySearch::reset()
{
	std::vector<u8>().swap(snapshot);
	std::vector<bool>().swap(candidates);
	matches = 0;
}

void MemorySearch::start(const u8 *ram, u32 ramSize, ValueType type, const u32 *value)
{
	reset();
	valueType = type;
	const u32 step = width(type);
	snapshot.assign(ram, ram + ramSize);
	candidates.assign(ramSize / step, value == nullptr);
	if (value == nullptr)
	{
		matches = candidates.size();
		return;
	}
	for (size_t i = 0; i < candidates.size(); i++)
		if (read(ram, (u32)i * step) == *value)
		{
			candidates[i] = true;
			matches++;
		}
}

void MemorySearch::refine(const u8 *ram, u32 ramSize, Filter filter, u32 value)
{
	if (!active())
		return;
	if (ramSize != snapshot.size())
	{
		// Different platform: previous results are meaningless
		reset();
		return;
	}
	const u32 step = width(valueType);
	matches = 0;
	for (size_t i = 0; i < candidates.size(); i++)
	{
		if (!candidates[i])
			continue;
		const u32 address = (u32)i * step;
		const u32 cur = read(ram, address);
		const u32 old = read(snapshot.data(), address);
		bool keep = false;
		switch (filter)
		{
		case Filter::Equal:
			keep = cur == value;
			break;
		case Filter::Changed:
			keep = cur != old;
			break;
		case Filter::Unchanged:
			keep = cur == old;
			break;
		case Filter::Increased:
		case Filter::Decreased:
			if (valueType == ValueType::Float)
			{
				float c, o;
				memcpy(&c, &cur, sizeof(c));
				memcpy(&o, &old, sizeof(o));
				keep = filter == Filter::Increased ? c > o : c < o;
			}
			else
			{
				keep = filter == Filter::Increased ? cur > old : cur < old;
			}
			break;
		}
		candidates[i] = keep;
		if (keep)
			matches++;
	}
	memcpy(snapshot.data(), ram, ramSize);
}

std::vector<u32> MemorySearch::results(size_t max) const
{
	std::vector<u32> list;
	const u32 step = width(valueType);
	for (size_t i = 0; i < candidates.size() && list.size() < max; i++)
		if (candidates[i])
			list.push_back((u32)i * step);
	return list;
}

bool MemorySearch::parse(const char *text, ValueType type, u32& value)
{
	while (*text == ' ')
		text++;
	if (*text == '\0')
		return false;
	char *end;
	errno = 0;
	if (type == ValueType::Float)
	{
		float f = strtof(text, &end);
		memcpy(&value, &f, sizeof(value));
	}
	else
	{
		const bool negative = *text == '-';
		const char *digits = negative ? text + 1 : text;
		const int base = digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X') ? 16 : 10;
		const long long v = strtoll(text, &end, base);
		const long long limit = 1ll << (width(type) * 8);
		if (v >= limit || v < -(limit / 2))
			return false;
		value = (u32)(v & (limit - 1));
	}
	if (end == text || errno == ERANGE)
		return false;
	while (*end == ' ')
		end++;
	return *end == '\0';
}
