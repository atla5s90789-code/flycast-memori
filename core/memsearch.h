/*
	Memory search (pencarian memori) for Flycast.

	This file is part of Flycast and is distributed under the terms of the
	GNU General Public License version 2 or later.
*/
#pragma once
#include "types.h"

#include <vector>

// Scans guest RAM for values and narrows the candidates over successive passes.
// Guest and supported hosts are both little-endian. Values are naturally aligned.
class MemorySearch
{
public:
	enum class ValueType { U8, U16, U32, Float };
	enum class Filter { Equal, Changed, Unchanged, Increased, Decreased };

	// First pass. If value is null, every address is a candidate (unknown value).
	void start(const u8 *ram, u32 ramSize, ValueType type, const u32 *value);
	// Next pass. 'value' is only used by Filter::Equal.
	void refine(const u8 *ram, u32 ramSize, Filter filter, u32 value = 0);
	void reset();

	bool active() const { return !snapshot.empty(); }
	ValueType type() const { return valueType; }
	u32 bits() const { return width(valueType) * 8; }
	size_t count() const { return matches; }
	// Addresses (RAM offsets) of at most 'max' candidates
	std::vector<u32> results(size_t max) const;
	u32 read(const u8 *ram, u32 address) const;

	static u32 width(ValueType type);
	// Parses a decimal, 0x-prefixed hexadecimal or float value. Returns false if invalid or out of range.
	static bool parse(const char *text, ValueType type, u32& value);

private:
	std::vector<u8> snapshot;
	std::vector<bool> candidates;
	size_t matches = 0;
	ValueType valueType = ValueType::U32;
};

extern MemorySearch memorySearch;
