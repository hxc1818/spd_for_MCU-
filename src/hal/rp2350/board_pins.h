/* rp2350 board layer - pin map, sentinel policy and pin-group helpers.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * This is the host-visible half of boards/spd_rp2350.h: the board header
 * includes it after pico2.h, and host tests include it directly (the board
 * header itself needs the pico-sdk). It must therefore stay free of pico-sdk
 * headers and of any target-only construct.
 *
 * SENTINEL POLICY
 *   Every pin is either SPD_BOARD_PIN_UNASSIGNED (0xFF) until the schematic
 *   assigns it, or a real GPIO number 0..SPD_BOARD_PIN_MAX. 0xFF is
 *   deliberately outside the RP2350A range (GPIO0..29), so a sentinel can
 *   never be mistaken for a real pin; no pin is ever written as a bare 0xFF.
 *
 *   Pins come in functional groups (LCD, touch, SD, I2S, PSRAM). The rules
 *   boards/spd_rp2350.h enforces at compile time (and tests/hal/
 *   test_wave55_pico_board.cpp re-checks on the host) are:
 *     - required pins of a group are all assigned or all unassigned;
 *     - optional pins (LCD_RST, LCD_BL, TOUCH_IRQ, SD_D1..D3) may stay
 *       unassigned while their group is wired;
 *     - SD data lines D1..D3 are all-or-nothing among themselves;
 *     - no two assigned pins share a GPIO.
 *   SPD_BOARD_<GROUP>_WIRED is 1 only when the required pins are assigned.
 *
 * SPD_BOARD_* are our own names, deliberately NOT PICO_DEFAULT_*, so that no
 * SDK code path starts using them by accident before the pinout is settled.
 * Assign pins in the table below or with -D at configure time: every entry is
 * #ifndef-guarded, so both work and the checks see the same values.
 */
#ifndef SPD_HAL_RP2350_BOARD_PINS_H
#define SPD_HAL_RP2350_BOARD_PINS_H

/* ---------------------------------------------------------------------
 * Sentinel and valid range
 * ------------------------------------------------------------------ */

#ifndef SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_PIN_UNASSIGNED 0xFF
#endif

/* Highest GPIO of the MCU: RP2350A (pico2) has GPIO0..29, RP2350B 0..47.
 * Override with -DSPD_BOARD_PIN_MAX=47 only for a B-package board. */
#ifndef SPD_BOARD_PIN_MAX
#define SPD_BOARD_PIN_MAX 29
#endif

#define SPD_BOARD_PIN_IS_ASSIGNED(pin) ((pin) != SPD_BOARD_PIN_UNASSIGNED)
#define SPD_BOARD_PIN_IS_UNASSIGNED(pin) ((pin) == SPD_BOARD_PIN_UNASSIGNED)
#define SPD_BOARD_PIN_IN_RANGE(pin) \
	(SPD_BOARD_PIN_IS_UNASSIGNED(pin) || \
	 ((pin) >= 0 && (pin) <= SPD_BOARD_PIN_MAX))

/* ---------------------------------------------------------------------
 * Pin table - one entry per signal, grouped by peripheral.
 *
 * TODO(schematic): replace the sentinel defaults with GPIO numbers from the
 * board schematic. The pin roles below say what the schematic must provide.
 * ------------------------------------------------------------------ */

/* LCD - SPI TFT panel, 480x320 RGB565 (ILI9488/ST7796 class).
 *   SCK   SPI clock   (panel SCL/SCK)
 *   MOSI  SPI data    (panel SDA/SDI)
 *   CS    chip select (active low)
 *   DC    data/command select (high = data)
 *   RST   reset (active low); optional, may be tied to the board reset
 *   BL    backlight enable; optional, may be tied high on the module */
#ifndef SPD_BOARD_LCD_SCK
#define SPD_BOARD_LCD_SCK SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_LCD_MOSI
#define SPD_BOARD_LCD_MOSI SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_LCD_CS
#define SPD_BOARD_LCD_CS SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_LCD_DC
#define SPD_BOARD_LCD_DC SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_LCD_RST
#define SPD_BOARD_LCD_RST SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_LCD_BL
#define SPD_BOARD_LCD_BL SPD_BOARD_PIN_UNASSIGNED
#endif

/* SPI instance the panel is on: 0 = spi0, 1 = spi1. SCK and MOSI must be
 * valid alternate-function pins for that instance (RP2350 GPIO function
 * table). SPD_BOARD_PIN_UNASSIGNED until the schematic says which. */
#ifndef SPD_BOARD_LCD_SPI
#define SPD_BOARD_LCD_SPI SPD_BOARD_PIN_UNASSIGNED
#endif

/* Touch - I2C controller on the panel.
 *   SDA   I2C data
 *   SCL   I2C clock
 *   IRQ   interrupt input; optional (the driver may poll instead) */
#ifndef SPD_BOARD_TOUCH_SDA
#define SPD_BOARD_TOUCH_SDA SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_TOUCH_SCL
#define SPD_BOARD_TOUCH_SCL SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_TOUCH_IRQ
#define SPD_BOARD_TOUCH_IRQ SPD_BOARD_PIN_UNASSIGNED
#endif

/* SD card - SDIO 1-bit minimum, 4-bit when D1..D3 are wired.
 *   CLK   clock
 *   CMD   command (MOSI in SPI mode)
 *   D0    data 0  (MISO in SPI mode)
 *   D1..D3  data 1..3; optional, all three or none (4-bit bus) */
#ifndef SPD_BOARD_SD_CLK
#define SPD_BOARD_SD_CLK SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_SD_CMD
#define SPD_BOARD_SD_CMD SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_SD_D0
#define SPD_BOARD_SD_D0 SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_SD_D1
#define SPD_BOARD_SD_D1 SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_SD_D2
#define SPD_BOARD_SD_D2 SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_SD_D3
#define SPD_BOARD_SD_D3 SPD_BOARD_PIN_UNASSIGNED
#endif

/* I2S audio DAC (e.g. PCM5102A).
 *   DATA  serial audio data (DIN of the DAC)
 *   BCLK  bit clock
 *   LRCK  left/right (word) clock - MUST be BCLK + 1: the PIO side-set pin
 *         group is contiguous and BCLK is its base. */
#ifndef SPD_BOARD_I2S_DATA
#define SPD_BOARD_I2S_DATA SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_I2S_BCLK
#define SPD_BOARD_I2S_BCLK SPD_BOARD_PIN_UNASSIGNED
#endif
#ifndef SPD_BOARD_I2S_LRCK
#define SPD_BOARD_I2S_LRCK SPD_BOARD_PIN_UNASSIGNED
#endif

/* PSRAM - 8 MB QSPI PSRAM. It shares the QSPI clock/data lines with the boot
 * flash, so chip select is its only dedicated pin. Consumed by the rp2350
 * backend once a PSRAM driver/allocator exists (PICO-15). */
#ifndef SPD_BOARD_PSRAM_CS
#define SPD_BOARD_PSRAM_CS SPD_BOARD_PIN_UNASSIGNED
#endif

/* ---------------------------------------------------------------------
 * Group helpers
 *
 * A "group state" is 0 when every pin is unassigned, N when every pin is
 * assigned, and in between for a partial map (which the board header
 * rejects). Written so the same expressions work in #if (C, C++ and
 * assembler) and in static_assert.
 * ------------------------------------------------------------------ */

#define SPD_BOARD_ASSIGNED_COUNT_2(a, b) \
	(((a) != SPD_BOARD_PIN_UNASSIGNED) + ((b) != SPD_BOARD_PIN_UNASSIGNED))

#define SPD_BOARD_ASSIGNED_COUNT_3(a, b, c) \
	(SPD_BOARD_ASSIGNED_COUNT_2(a, b) + ((c) != SPD_BOARD_PIN_UNASSIGNED))

#define SPD_BOARD_ASSIGNED_COUNT_4(a, b, c, d) \
	(SPD_BOARD_ASSIGNED_COUNT_3(a, b, c) + ((d) != SPD_BOARD_PIN_UNASSIGNED))

#define SPD_BOARD_PINS_ALL_OR_NONE_2(a, b) \
	(SPD_BOARD_ASSIGNED_COUNT_2(a, b) == 0 || \
	 SPD_BOARD_ASSIGNED_COUNT_2(a, b) == 2)

#define SPD_BOARD_PINS_ALL_OR_NONE_3(a, b, c) \
	(SPD_BOARD_ASSIGNED_COUNT_3(a, b, c) == 0 || \
	 SPD_BOARD_ASSIGNED_COUNT_3(a, b, c) == 3)

#define SPD_BOARD_PINS_ALL_OR_NONE_4(a, b, c, d) \
	(SPD_BOARD_ASSIGNED_COUNT_4(a, b, c, d) == 0 || \
	 SPD_BOARD_ASSIGNED_COUNT_4(a, b, c, d) == 4)

#define SPD_BOARD_PINS_ALL_ASSIGNED_2(a, b) (SPD_BOARD_ASSIGNED_COUNT_2(a, b) == 2)
#define SPD_BOARD_PINS_ALL_ASSIGNED_3(a, b, c) \
	(SPD_BOARD_ASSIGNED_COUNT_3(a, b, c) == 3)
#define SPD_BOARD_PINS_ALL_ASSIGNED_4(a, b, c, d) \
	(SPD_BOARD_ASSIGNED_COUNT_4(a, b, c, d) == 4)

/* One wired flag per group, evaluated from the table above. The HAL uses
 * these instead of re-deriving the same condition at each call site. */
#define SPD_BOARD_LCD_WIRED \
	SPD_BOARD_PINS_ALL_ASSIGNED_4(SPD_BOARD_LCD_SCK, SPD_BOARD_LCD_MOSI, \
	                             SPD_BOARD_LCD_CS, SPD_BOARD_LCD_DC)
#define SPD_BOARD_TOUCH_WIRED \
	SPD_BOARD_PINS_ALL_ASSIGNED_2(SPD_BOARD_TOUCH_SDA, SPD_BOARD_TOUCH_SCL)
#define SPD_BOARD_SD_WIRED \
	SPD_BOARD_PINS_ALL_ASSIGNED_3(SPD_BOARD_SD_CLK, SPD_BOARD_SD_CMD, \
	                             SPD_BOARD_SD_D0)
#define SPD_BOARD_SD_4BIT \
	SPD_BOARD_PINS_ALL_ASSIGNED_3(SPD_BOARD_SD_D1, SPD_BOARD_SD_D2, \
	                             SPD_BOARD_SD_D3)
#define SPD_BOARD_I2S_WIRED \
	SPD_BOARD_PINS_ALL_ASSIGNED_3(SPD_BOARD_I2S_DATA, SPD_BOARD_I2S_BCLK, \
	                             SPD_BOARD_I2S_LRCK)
#define SPD_BOARD_PSRAM_WIRED SPD_BOARD_PIN_IS_ASSIGNED(SPD_BOARD_PSRAM_CS)

/* Compile-time assert that also works in the SDK's C TUs: C++11 has the
 * keyword, C11 the _Static_assert keyword, older dialects (and assembler)
 * simply skip the check - the C++ static_asserts below still cover every
 * pin for the firmware. */
#if defined(__ASSEMBLER__)
#define SPD_BOARD_STATIC_ASSERT(cond, msg)
#elif defined(__cplusplus) && __cplusplus >= 201103L
#define SPD_BOARD_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define SPD_BOARD_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#else
#define SPD_BOARD_STATIC_ASSERT(cond, msg)
#endif

/* ---------------------------------------------------------------------
 * Host-side helpers (C++14 and later: the firmware and the host tests)
 * ------------------------------------------------------------------ */

#if defined(__cplusplus) && __cplusplus >= 201402L

namespace spd {
namespace pico {
namespace board {

constexpr int kPinUnassigned = SPD_BOARD_PIN_UNASSIGNED;
constexpr int kPinMax = SPD_BOARD_PIN_MAX;

/* Every pin of the board table, in one place: the range and collision
 * checks (and the host test) walk this array instead of repeating the list. */
constexpr int kBoardPins[] = {
	SPD_BOARD_LCD_SCK,  SPD_BOARD_LCD_MOSI, SPD_BOARD_LCD_CS,
	SPD_BOARD_LCD_DC,   SPD_BOARD_LCD_RST,  SPD_BOARD_LCD_BL,
	SPD_BOARD_TOUCH_SDA, SPD_BOARD_TOUCH_SCL, SPD_BOARD_TOUCH_IRQ,
	SPD_BOARD_SD_CLK,   SPD_BOARD_SD_CMD,   SPD_BOARD_SD_D0,
	SPD_BOARD_SD_D1,    SPD_BOARD_SD_D2,    SPD_BOARD_SD_D3,
	SPD_BOARD_I2S_DATA, SPD_BOARD_I2S_BCLK, SPD_BOARD_I2S_LRCK,
	SPD_BOARD_PSRAM_CS,
};
constexpr int kBoardPinCount =
	(int)(sizeof(kBoardPins) / sizeof(kBoardPins[0]));

constexpr bool assigned(int pin) { return pin != kPinUnassigned; }
constexpr bool unassigned(int pin) { return pin == kPinUnassigned; }

constexpr bool inRange(int pin) {
	return unassigned(pin) || (pin >= 0 && pin <= kPinMax);
}

/* All unassigned, all assigned, or an invalid mix. */
enum class GroupState { AllUnassigned, AllAssigned, Mixed };

constexpr GroupState groupState(const int* pins, int count) {
	bool anyAssigned = false;
	bool anyUnassigned = false;
	for (int i = 0; i < count; ++i) {
		if (assigned(pins[i])) {
			anyAssigned = true;
		} else {
			anyUnassigned = true;
		}
	}
	if (anyAssigned && anyUnassigned) return GroupState::Mixed;
	return anyAssigned ? GroupState::AllAssigned : GroupState::AllUnassigned;
}

constexpr bool allInRange(const int* pins, int count) {
	for (int i = 0; i < count; ++i) {
		if (!inRange(pins[i])) return false;
	}
	return true;
}

/* No GPIO drives two signals. Unassigned entries never collide.
 * O(n^2) on 19 pins at compile time - deliberate, it needs no sorting. */
constexpr bool uniqueAssigned(const int* pins, int count) {
	for (int i = 0; i < count; ++i) {
		if (unassigned(pins[i])) continue;
		for (int j = i + 1; j < count; ++j) {
			if (pins[i] == pins[j]) return false;
		}
	}
	return true;
}

}  // namespace board
}  // namespace pico
}  // namespace spd

#endif /* C++14 host helpers */

#endif /* SPD_HAL_RP2350_BOARD_PINS_H */
