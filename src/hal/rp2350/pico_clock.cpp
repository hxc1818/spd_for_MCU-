/* rp2350 HAL backend - time and RNG.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * hal.h group 5 (monotonic milliseconds) plus the backend-only microsecond
 * clock and hardware RNG declared in pico_hal.h. Both are guarded: on a host
 * build (no SDK) a steady clock and a xorshift PRNG keep the same contract.
 */
#include "hal/rp2350/pico_hal.h"

#include <chrono>
#include <cstdint>

#if __has_include("pico/stdlib.h")
#define SPD_PICO_HAVE_SDK 1
#include "pico/stdlib.h"
#if __has_include("hardware/rand.h")
#define SPD_PICO_HAVE_RAND 1
#include "hardware/rand.h"
#endif
#endif

namespace spd {
namespace pico {

namespace {

/* xorshift32: two words of state, no library, deterministic from the seed.
 * Only used when the RP2350 RNG is unavailable (host fallback build). */
uint32_t xorshift32(void) {
	static uint32_t state = 0;
	if (state == 0) {
		const uint64_t seed = static_cast<uint64_t>(
		    std::chrono::steady_clock::now().time_since_epoch().count());
		state = static_cast<uint32_t>(seed ^ (seed >> 32));
		if (state == 0) state = 0x9E3779B9u;
	}
	uint32_t x = state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	state = x;
	return x;
}

std::chrono::steady_clock::time_point host_epoch() {
	static const std::chrono::steady_clock::time_point epoch =
	    std::chrono::steady_clock::now();
	return epoch;
}

}  /* namespace */

uint32_t random_u32(void) {
#if defined(SPD_PICO_HAVE_RAND)
	return get_rand_32();
#else
	return xorshift32();
#endif
}

uint64_t time_us(void) {
#if defined(SPD_PICO_HAVE_SDK)
	return to_us_since_boot(get_absolute_time());
#else
	const std::chrono::steady_clock::duration elapsed =
	    std::chrono::steady_clock::now() - host_epoch();
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(elapsed)
	        .count());
#endif
}

}  // namespace pico
}  // namespace spd

extern "C" uint64_t hal_time_ms(void) {
	return spd::pico::time_us() / 1000u;
}
