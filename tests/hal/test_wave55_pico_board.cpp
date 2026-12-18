// Host test for the RP2350 board pin policy (src/hal/rp2350/board_pins.h).
//
// WHAT THIS PINS
//  1. The sentinel: 0xFF, outside the RP2350A GPIO range, so an unassigned pin
//     can never be mistaken for a real one.
//  2. The group macros boards/spd_rp2350.h feeds to SPD_BOARD_STATIC_ASSERT:
//     all-or-none for 2/3/4 pins, and all-assigned in both directions.
//  3. The constexpr helpers: assigned/unassigned/inRange/groupState/
//     allInRange/uniqueAssigned - including duplicate sentinels, which are
//     allowed because unassigned pins collide with nothing.
//  4. The real board table: every pin in range, no two signals on one GPIO,
//     every required group all-or-none, SD data lines all-or-none, the
//     SPD_BOARD_<GROUP>_WIRED flags agree with groupState(), and a wired I2S
//     DAC has LRCK == BCLK + 1.
//
// boards/spd_rp2350.h itself cannot be included here: it needs pico2.h and the
// pico-sdk. It applies exactly these checks at compile time through the same
// macros and helpers, so this test is the host-side guard for its pin map.

#include "hal/rp2350/board_pins.h"

#include <cstdio>

using spd::pico::board::GroupState;
using spd::pico::board::allInRange;
using spd::pico::board::assigned;
using spd::pico::board::groupState;
using spd::pico::board::inRange;
using spd::pico::board::kBoardPinCount;
using spd::pico::board::kBoardPins;
using spd::pico::board::kPinMax;
using spd::pico::board::kPinUnassigned;
using spd::pico::board::unassigned;
using spd::pico::board::uniqueAssigned;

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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

// ------------------------------------------------- 1: the sentinel
static_assert(SPD_BOARD_PIN_UNASSIGNED == 0xFF,
              "the sentinel is 0xFF by policy");
static_assert(SPD_BOARD_PIN_MAX < SPD_BOARD_PIN_UNASSIGNED,
              "the sentinel must be outside the GPIO range");
static_assert(SPD_BOARD_PIN_MAX + 1 < SPD_BOARD_PIN_UNASSIGNED,
              "one past the last GPIO is still not the sentinel");
static_assert(SPD_BOARD_PIN_IS_UNASSIGNED(SPD_BOARD_PIN_UNASSIGNED),
              "0xFF is unassigned");
static_assert(!SPD_BOARD_PIN_IS_ASSIGNED(SPD_BOARD_PIN_UNASSIGNED),
              "0xFF is never assigned");
static_assert(SPD_BOARD_PIN_IS_ASSIGNED(0), "GPIO0 is assigned");
static_assert(SPD_BOARD_PIN_IN_RANGE(0), "GPIO0 is in range");
static_assert(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_PIN_MAX),
              "the last GPIO is in range");
static_assert(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_PIN_UNASSIGNED),
              "the sentinel is allowed");
static_assert(!SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_PIN_MAX + 1),
              "one past the last GPIO is out of range");
static_assert(SPD_BOARD_LCD_SPI == SPD_BOARD_PIN_UNASSIGNED ||
                  SPD_BOARD_LCD_SPI == 0 || SPD_BOARD_LCD_SPI == 1,
              "the LCD SPI instance is 0, 1 or unassigned");

// ------------------------------------------- 2: the all-or-none macros
static_assert(SPD_BOARD_PINS_ALL_OR_NONE_2(0xFF, 0xFF),
              "both unassigned is a valid pair");
static_assert(SPD_BOARD_PINS_ALL_OR_NONE_2(4, 5),
              "both assigned is a valid pair");
static_assert(!SPD_BOARD_PINS_ALL_OR_NONE_2(4, 0xFF),
              "a half-assigned pair is rejected");
static_assert(!SPD_BOARD_PINS_ALL_OR_NONE_2(0xFF, 4),
              "a half-assigned pair is rejected (either order)");
static_assert(SPD_BOARD_PINS_ALL_OR_NONE_3(0xFF, 0xFF, 0xFF),
              "three unassigned");
static_assert(SPD_BOARD_PINS_ALL_OR_NONE_3(4, 5, 6), "three assigned");
static_assert(!SPD_BOARD_PINS_ALL_OR_NONE_3(4, 0xFF, 6),
              "a half-assigned triple is rejected");
static_assert(SPD_BOARD_PINS_ALL_OR_NONE_4(0xFF, 0xFF, 0xFF, 0xFF),
              "four unassigned");
static_assert(SPD_BOARD_PINS_ALL_OR_NONE_4(4, 5, 6, 7), "four assigned");
static_assert(!SPD_BOARD_PINS_ALL_OR_NONE_4(4, 5, 6, 0xFF),
              "a half-assigned quad is rejected");
static_assert(SPD_BOARD_PINS_ALL_ASSIGNED_2(4, 5), "both assigned");
static_assert(!SPD_BOARD_PINS_ALL_ASSIGNED_2(0xFF, 0xFF),
              "unassigned is not assigned");
static_assert(!SPD_BOARD_PINS_ALL_ASSIGNED_2(4, 0xFF), "partial is not all");

// ------------------------------------------- 3: the real board pin table
static_assert(allInRange(kBoardPins, kBoardPinCount),
              "every board pin is a GPIO or the sentinel");
static_assert(uniqueAssigned(kBoardPins, kBoardPinCount),
              "no two board signals share a GPIO");

constexpr int kLcdCore[] = { SPD_BOARD_LCD_SCK, SPD_BOARD_LCD_MOSI,
	                        SPD_BOARD_LCD_CS, SPD_BOARD_LCD_DC };
constexpr int kTouchCore[] = { SPD_BOARD_TOUCH_SDA, SPD_BOARD_TOUCH_SCL };
constexpr int kSdCore[] = { SPD_BOARD_SD_CLK, SPD_BOARD_SD_CMD,
	                       SPD_BOARD_SD_D0 };
constexpr int kSdData[] = { SPD_BOARD_SD_D1, SPD_BOARD_SD_D2,
	                       SPD_BOARD_SD_D3 };
constexpr int kI2s[] = { SPD_BOARD_I2S_DATA, SPD_BOARD_I2S_BCLK,
	                    SPD_BOARD_I2S_LRCK };

static_assert(groupState(kLcdCore, 4) != GroupState::Mixed,
              "LCD required pins are all assigned or all unassigned");
static_assert(groupState(kTouchCore, 2) != GroupState::Mixed,
              "touch SDA/SCL are both assigned or both unassigned");
static_assert(groupState(kSdCore, 3) != GroupState::Mixed,
              "SD CLK/CMD/D0 are all assigned or all unassigned");
static_assert(groupState(kSdData, 3) != GroupState::Mixed,
              "SD D1/D2/D3 are all assigned (4-bit) or all unassigned (1-bit)");
static_assert(groupState(kI2s, 3) != GroupState::Mixed,
              "I2S DATA/BCLK/LRCK are all assigned or all unassigned");

static_assert((SPD_BOARD_LCD_WIRED != 0) ==
                  (groupState(kLcdCore, 4) == GroupState::AllAssigned),
              "SPD_BOARD_LCD_WIRED matches the pin group");
static_assert((SPD_BOARD_TOUCH_WIRED != 0) ==
                  (groupState(kTouchCore, 2) == GroupState::AllAssigned),
              "SPD_BOARD_TOUCH_WIRED matches the pin group");
static_assert((SPD_BOARD_SD_WIRED != 0) ==
                  (groupState(kSdCore, 3) == GroupState::AllAssigned),
              "SPD_BOARD_SD_WIRED matches the pin group");
static_assert((SPD_BOARD_SD_4BIT != 0) ==
                  (groupState(kSdData, 3) == GroupState::AllAssigned),
              "SPD_BOARD_SD_4BIT matches the data lines");
static_assert((SPD_BOARD_I2S_WIRED != 0) ==
                  (groupState(kI2s, 3) == GroupState::AllAssigned),
              "SPD_BOARD_I2S_WIRED matches the pin group");
static_assert((SPD_BOARD_PSRAM_WIRED != 0) ==
                  assigned(SPD_BOARD_PSRAM_CS),
              "SPD_BOARD_PSRAM_WIRED matches the CS pin");

static_assert(!SPD_BOARD_I2S_WIRED ||
                  SPD_BOARD_I2S_LRCK == SPD_BOARD_I2S_BCLK + 1,
              "a wired I2S DAC keeps LRCK = BCLK + 1");

// ------------------------------------------- 4: helper behaviour
void test_helpers() {
	checkEq((int)assigned(kPinUnassigned), 0, "assigned(sentinel) is false");
	checkEq((int)unassigned(kPinUnassigned), 1, "unassigned(sentinel) is true");
	checkEq((int)assigned(0), 1, "assigned(0) is true");
	checkEq((int)unassigned(0), 0, "unassigned(0) is false");

	checkEq((int)inRange(kPinUnassigned), 1, "the sentinel is allowed");
	checkEq((int)inRange(0), 1, "GPIO0 is allowed");
	checkEq((int)inRange(kPinMax), 1, "the last GPIO is allowed");
	checkEq((int)inRange(-1), 0, "a negative pin is rejected");
	checkEq((int)inRange(kPinMax + 1), 0, "one past the last GPIO is rejected");

	const int allNone[] = { kPinUnassigned, kPinUnassigned, kPinUnassigned };
	const int allSet[] = { 5, 6, 7 };
	const int mixed[] = { 5, kPinUnassigned, 7 };
	check(groupState(allNone, 3) == GroupState::AllUnassigned,
	      "groupState: all unassigned");
	check(groupState(allSet, 3) == GroupState::AllAssigned,
	      "groupState: all assigned");
	check(groupState(mixed, 3) == GroupState::Mixed, "groupState: mixed");
	check(groupState(allSet, 0) == GroupState::AllUnassigned,
	      "groupState: empty group is not mixed");
	check(groupState(allNone, 0) == GroupState::AllUnassigned,
	      "groupState: null pins with count 0");

	checkEq((int)allInRange(allSet, 3), 1, "allInRange: valid set");
	checkEq((int)allInRange(mixed, 3), 1, "allInRange: sentinel is valid");
	const int bad[] = { 5, kPinMax + 1 };
	checkEq((int)allInRange(bad, 2), 0, "allInRange: out-of-range pin");

	const int unique[] = { 5, 6, 7 };
	const int duplicate[] = { 5, 6, 5 };
	const int sentinels[] = { kPinUnassigned, kPinUnassigned };
	const int sentinelAndPin[] = { kPinUnassigned, 6 };
	checkEq((int)uniqueAssigned(unique, 3), 1, "uniqueAssigned: distinct");
	checkEq((int)uniqueAssigned(duplicate, 3), 0,
	        "uniqueAssigned: duplicate GPIO");
	checkEq((int)uniqueAssigned(sentinels, 2), 1,
	        "uniqueAssigned: duplicate sentinels do not collide");
	checkEq((int)uniqueAssigned(sentinelAndPin, 2), 1,
	        "uniqueAssigned: a sentinel never collides");
	checkEq((int)uniqueAssigned(unique, 0), 1, "uniqueAssigned: empty");
}

}  // namespace

int main() {
	test_helpers();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave55 pico board: all %d checks passed\n", g_checks);
	return 0;
}
