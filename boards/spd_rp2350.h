/*
 * spd_rp2350.h - board header for the spd_mcu target hardware.
 *
 * The BOM is RP2350 + 16 MB QSPI flash + 8 MB PSRAM. No stock pico-sdk board
 * matches that: `pico2` is RP2350A with 4 MB flash, `pico2_w` adds WiFi. Using
 * `pico2` would therefore configure PICO_FLASH_SIZE_BYTES as 4 MB, and every
 * downstream assumption (linker script reserving flash for littlefs, partition
 * offsets, OTA slots) would be silently wrong.
 *
 * Strategy: do NOT hand-copy pico2.h. A copied header breaks the moment the SDK
 * adds a macro, and the failure is a confusing compile error deep in the SDK
 * rather than here. Instead this file includes the stock `pico2` header and
 * overrides only the values that differ. Everything the SDK expects is
 * inherited; only our deltas are stated.
 *
 * PICO_BOARD_HEADER_DIRS contains both this directory and the SDK's own
 * boards/include/boards, so `#include "pico2.h"` resolves to the stock header.
 *
 * The pin map is in src/hal/rp2350/board_pins.h, not here: host tests cannot
 * include this header (it needs the SDK) but must still check the pin table and
 * its policy. This header includes it with a relative path so the include works
 * in every SDK translation unit, including the C files that include the board
 * header through pico.h before any project include directory is applied.
 * Bring-up procedure: docs/RP2350.md.
 *
 * UNVERIFIED ON SDK: this file was written without a pico-sdk checkout
 * available (none on the author's machine). The first pico CI run is its first
 * compile. If it fails, the fallback is one cache flag:
 *     -DSPD_PICO_CUSTOM_BOARD=OFF
 * which skips this header entirely and uses the stock `pico2` board, accepting
 * its 4 MB flash size.
 *
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 */
#ifndef _BOARDS_SPD_RP2350_H
#define _BOARDS_SPD_RP2350_H

/* Pull in the stock RP2350A definition first: architecture, boot2 source,
 * default pins, UART/I2C/SPI/PWM defaults, PICO_RP2350A. */
#include "pico2.h"

/* ------------------------------------------------------------------ deltas */

/* 16 MB QSPI flash (pico2.h sets 4 MB). */
#undef PICO_FLASH_SIZE_BYTES
#define PICO_FLASH_SIZE_BYTES (16 * 1024 * 1024)

/* Pin table, sentinel policy and group helpers (host-visible half). */
#include "../src/hal/rp2350/board_pins.h"

#define SPD_BOARD_VERSION_MAJOR 0
#define SPD_BOARD_VERSION_MINOR 1

/* ---------------------------------------------------------------------------
 * Pin-map checks
 *
 * Every pin must be the 0xFF sentinel or a real GPIO, and the pins of one
 * peripheral must move together. These are compile-time on purpose: a wrong
 * pin map must fail the build, not produce a blank screen or silence on
 * hardware. The sentinel policy and the per-signal roles are documented in
 * board_pins.h.
 * ------------------------------------------------------------------------ */

SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_LCD_SCK),
                        "SPD_BOARD_LCD_SCK must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_LCD_MOSI),
                        "SPD_BOARD_LCD_MOSI must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_LCD_CS),
                        "SPD_BOARD_LCD_CS must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_LCD_DC),
                        "SPD_BOARD_LCD_DC must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_LCD_RST),
                        "SPD_BOARD_LCD_RST must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_LCD_BL),
                        "SPD_BOARD_LCD_BL must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_TOUCH_SDA),
                        "SPD_BOARD_TOUCH_SDA must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_TOUCH_SCL),
                        "SPD_BOARD_TOUCH_SCL must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_TOUCH_IRQ),
                        "SPD_BOARD_TOUCH_IRQ must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_SD_CLK),
                        "SPD_BOARD_SD_CLK must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_SD_CMD),
                        "SPD_BOARD_SD_CMD must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_SD_D0),
                        "SPD_BOARD_SD_D0 must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_SD_D1),
                        "SPD_BOARD_SD_D1 must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_SD_D2),
                        "SPD_BOARD_SD_D2 must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_SD_D3),
                        "SPD_BOARD_SD_D3 must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_I2S_DATA),
                        "SPD_BOARD_I2S_DATA must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_I2S_BCLK),
                        "SPD_BOARD_I2S_BCLK must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_I2S_LRCK),
                        "SPD_BOARD_I2S_LRCK must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_PIN_IN_RANGE(SPD_BOARD_PSRAM_CS),
                        "SPD_BOARD_PSRAM_CS must be a GPIO or SPD_BOARD_PIN_UNASSIGNED");

/* The SPI instance is an index, not a GPIO: 0, 1 or the sentinel. */
SPD_BOARD_STATIC_ASSERT(SPD_BOARD_LCD_SPI == SPD_BOARD_PIN_UNASSIGNED ||
                           SPD_BOARD_LCD_SPI == 0 || SPD_BOARD_LCD_SPI == 1,
                       "SPD_BOARD_LCD_SPI must be 0 (spi0), 1 (spi1) or unassigned");

/* Required pins of a group are all assigned or all unassigned. */
SPD_BOARD_STATIC_ASSERT(
	SPD_BOARD_PINS_ALL_OR_NONE_4(SPD_BOARD_LCD_SCK, SPD_BOARD_LCD_MOSI,
	                            SPD_BOARD_LCD_CS, SPD_BOARD_LCD_DC),
	"LCD pins (SCK/MOSI/CS/DC) must be all assigned or all unassigned");
SPD_BOARD_STATIC_ASSERT(
	SPD_BOARD_PINS_ALL_OR_NONE_2(SPD_BOARD_TOUCH_SDA, SPD_BOARD_TOUCH_SCL),
	"touch pins (SDA/SCL) must be both assigned or both unassigned");
SPD_BOARD_STATIC_ASSERT(
	SPD_BOARD_PINS_ALL_OR_NONE_3(SPD_BOARD_SD_CLK, SPD_BOARD_SD_CMD,
	                            SPD_BOARD_SD_D0),
	"SD pins (CLK/CMD/D0) must be all assigned or all unassigned");
SPD_BOARD_STATIC_ASSERT(
	SPD_BOARD_PINS_ALL_OR_NONE_3(SPD_BOARD_SD_D1, SPD_BOARD_SD_D2,
	                            SPD_BOARD_SD_D3),
	"SD data pins (D1/D2/D3) must be all assigned (4-bit) or all unassigned (1-bit)");
SPD_BOARD_STATIC_ASSERT(
	SPD_BOARD_PINS_ALL_OR_NONE_3(SPD_BOARD_I2S_DATA, SPD_BOARD_I2S_BCLK,
	                            SPD_BOARD_I2S_LRCK),
	"I2S pins (DATA/BCLK/LRCK) must be all assigned or all unassigned");

/* The PIO side-set pin group is contiguous: LRCK is BCLK + 1. Checked only
 * when a DAC is wired - 0xFF + 1 is not a pin. */
SPD_BOARD_STATIC_ASSERT(
	!SPD_BOARD_I2S_WIRED || SPD_BOARD_I2S_LRCK == (SPD_BOARD_I2S_BCLK + 1),
	"I2S LRCK must be BCLK + 1 (PIO side-set pins are contiguous)");
SPD_BOARD_STATIC_ASSERT(
	!SPD_BOARD_I2S_WIRED || (SPD_BOARD_I2S_DATA != SPD_BOARD_I2S_BCLK &&
	                        SPD_BOARD_I2S_DATA != SPD_BOARD_I2S_LRCK),
	"I2S DATA collides with BCLK/LRCK");

/* Range and cross-group collisions over the whole table. C++ only: these need
 * the constexpr helpers in board_pins.h (the C TUs get the per-group checks
 * above, and the firmware itself is C++). */
#if defined(__cplusplus) && __cplusplus >= 201402L
static_assert(spd::pico::board::allInRange(spd::pico::board::kBoardPins,
                                          spd::pico::board::kBoardPinCount),
              "a board pin is neither a valid GPIO nor SPD_BOARD_PIN_UNASSIGNED");
static_assert(spd::pico::board::uniqueAssigned(spd::pico::board::kBoardPins,
                                              spd::pico::board::kBoardPinCount),
              "two board signals share one GPIO");
#endif

/* Native panel geometry, duplicated from hal.h on purpose: the linker script
 * and DMA setup need it at preprocessor time, before any C++ header is
 * considered. Keep in sync with HAL_DISPLAY_W/H. */
#define SPD_BOARD_DISPLAY_W 480
#define SPD_BOARD_DISPLAY_H 320

/* PSRAM: 8 MB external QSPI PSRAM, not present on any reference board, so the
 * SDK has no notion of it. These are ours, consumed by the rp2350 backend. */
#define SPD_BOARD_PSRAM_SIZE_BYTES (8u * 1024u * 1024u)

#endif /* _BOARDS_SPD_RP2350_H */
