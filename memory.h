// (C) 2018-2026 by Folkert van Heusden
// Released under MIT license

#pragma once

#include "gen.h"
#if IS_POSIX
#include <ArduinoJson.h>
#endif
#include <cstdint>
#if defined(BUILD_FOR_PICO2W) || defined(TEENSY4_1)  // TODO also teensy4.1?
#define __LITTLE_ENDIAN 1
#define __BYTE_ORDER __LITTLE_ENDIAN
#elif !defined(_WIN32) && !defined(__APPLE__)
#include <endian.h>
#endif

class memory
{
private:
	const uint32_t size     { 0       };
	uint8_t       *m        { nullptr };
#if defined(SHRIKE_FI)
	// no PSRAM: the heap has no single block large enough, so memory is a list of 16 kB blocks
	static constexpr uint32_t BLK_SHIFT = 14, BLK_MASK = (1u << BLK_SHIFT) - 1;
	uint8_t       *blk[64]  { };
	uint8_t       *p(const uint32_t a) const { return blk[a >> BLK_SHIFT] + (a & BLK_MASK); }
#else
	uint8_t       *p(const uint32_t a) const { return &m[a]; }
#endif

public:
	memory(const uint32_t size);
	~memory();

	uint32_t get_memory_size() const { return size; }

	void reset(const bool hard);

#if IS_POSIX
	JsonDocument serialize() const;
	static memory *deserialize(const JsonVariantConst j);
#endif

	uint16_t read_byte(const uint32_t a) const { return *p(a); }
	void write_byte(const uint32_t a, const uint16_t v) { *p(a) = v; }

#if __BYTE_ORDER == __LITTLE_ENDIAN
	uint16_t read_word(const uint32_t a) const { return *reinterpret_cast<uint16_t *>(p(a)); }
	void write_word(const uint32_t a, const uint16_t v) { *reinterpret_cast<uint16_t *>(p(a)) = v; }
#else
	uint16_t read_word(const uint32_t a) const { return m[a] | (m[a + 1] << 8); }
	void write_word(const uint32_t a, const uint16_t v) { m[a] = v; m[a + 1] = v >> 8; }
#endif
};
