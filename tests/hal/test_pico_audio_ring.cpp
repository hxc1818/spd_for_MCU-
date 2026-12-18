// Host test for the RP2350 I2S ring buffer (src/hal/rp2350/audio_ring.h).
//
// WHAT THIS PINS
//  1. The power-of-two rule: a ring only accepts capacities where the index
//     mask is a real modulo, and never a null buffer.
//  2. Free/available space from free-running 32-bit positions, including the
//     "consumer is ahead" and "more than a full ring behind" cases: both
//     report no room instead of underflowing.
//  3. Wrap-around writes across the end of the storage, and that a write never
//     overwrites unread words (the DMA consumer's invariant).
//  4. consumed_words() with a wrapping DMA transfer count.
//
// The DMA/PIO driver itself (pico_i2s.cpp) needs the pico-sdk and is compiled
// only by the spd_pico target; this test covers the arithmetic it relies on.

#include "hal/rp2350/audio_ring.h"

#include <cstdint>
#include <cstdio>

using spd::pico::AudioRing;
using spd::pico::consumed_words;
using spd::pico::is_power_of_two;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void test_power_of_two() {
	check(!is_power_of_two(0), "0 is not a power of two");
	check(is_power_of_two(1), "1 is a power of two");
	check(is_power_of_two(2), "2 is a power of two");
	check(!is_power_of_two(3), "3 is not a power of two");
	check(is_power_of_two(1024), "1024 is a power of two");
	check(!is_power_of_two(1000), "1000 is not a power of two");
}

void test_validity() {
	std::int32_t storage[8] = {};
	check(AudioRing(storage, 8).valid(), "power-of-two ring with storage");
	check(!AudioRing(storage, 6).valid(), "non-power-of-two capacity refused");
	check(!AudioRing(nullptr, 8).valid(), "null storage refused");
}

void test_positions() {
	std::int32_t storage[8] = {};
	AudioRing ring(storage, 8);

	check(ring.freeWords(0) == 8, "empty ring is all free");
	check(ring.availableWords(0) == 0, "empty ring has nothing to read");

	const std::int32_t words[8] = { 10, 11, 12, 13, 14, 15, 16, 17 };
	check(ring.write(words, 8, 0) == 8, "writes a full ring");
	check(ring.write(words, 1, 0) == 0, "full ring refuses more");
	check(ring.freeWords(0) == 0, "full ring reports no room");
	check(ring.availableWords(0) == 8, "full ring reports everything readable");
	check(ring.writePos() == 8, "write position advanced by the written count");

	check(ring.freeWords(3) == 3, "consumer at 3 leaves 3 free");
	check(ring.availableWords(3) == 5, "consumer at 3 has 5 to read");

	/* The consumer cannot legitimately be ahead, but stale/garbage input must
	 * not underflow into a huge free count. */
	check(ring.freeWords(9) == 0, "read position ahead reports no room");
	check(ring.freeWords(0xFFFFFFF0u) == 0, "far-behind consumer reports no room");
}

void test_wrap_and_no_overwrite() {
	std::int32_t storage[8] = {};
	AudioRing ring(storage, 8);

	/* Fill 6 words, then 2 more so the write pointer reaches the end. */
	const std::int32_t first[6] = { 1, 2, 3, 4, 5, 6 };
	check(ring.write(first, 6, 0) == 6, "first write takes 6");
	const std::int32_t second[2] = { 7, 8 };
	check(ring.write(second, 2, 0) == 2, "second write takes the last 2");
	check(ring.writePos() == 8, "write position reached the end");

	/* Consumer has read 6, so 6 are free: the next write wraps to index 0. */
	const std::int32_t third[6] = { 9, 10, 11, 12, 13, 14 };
	check(ring.write(third, 6, 6) == 6, "wrapped write takes 6");
	check(storage[0] == 9, "wrapped write lands at index 0");
	check(storage[1] == 10, "wrapped write lands at index 1");
	check(storage[2] == 11, "already-consumed word at index 2 is reused");
	check(storage[5] == 14, "already-consumed word at index 5 is reused");
	check(storage[6] == 7, "unread word at index 6 is untouched");
	check(storage[7] == 8, "unread word at index 7 is untouched");

	/* Full-history arithmetic: writePos 14, consumer 6 -> 8 available. */
	check(ring.availableWords(6) == 8, "wrapped positions measure a full ring");

	/* A stale (older) read position must never overwrite unread data. */
	check(ring.write(third, 6, 0) == 0,
	      "stale read position cannot overwrite unread data");
}

void test_counter_wrap() {
	std::int32_t storage[4] = {};
	AudioRing ring(storage, 4);

	/* Positions are modulo 2^32: writePos 0 seen from readPos 0xFFFFFFFE is
	 * the same ring state as writePos 2 seen from readPos 0 - two words in
	 * flight. The unsigned difference is what makes this work. */
	check(ring.freeWords(0xFFFFFFFEu) == 2,
	      "a read position just before the wrap leaves 2 free");
	check(ring.availableWords(0xFFFFFFFEu) == 2,
	      "a read position just before the wrap sees 2 in flight");

	/* consumed_words is a plain wrapping subtraction. */
	check(consumed_words(0xFFFFFFFFu, 0xFFFFFFFFu) == 0, "no transfers yet");
	check(consumed_words(0xFFFFFFFFu, 0xFFFFFFF0u) == 15, "15 words consumed");
	check(consumed_words(3u, 0xFFFFFFFEu) == 5u,
	      "transfer count wrap is one subtraction");
}

}  // namespace

int main() {
	test_power_of_two();
	test_validity();
	test_positions();
	test_wrap_and_no_overwrite();
	test_counter_wrap();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pico audio ring: all %d checks passed\n", g_checks);
	return 0;
}
