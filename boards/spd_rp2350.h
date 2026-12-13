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

/* The panel, SD card and audio codec are wired to specific pins; the defaults
 * inherited from pico2.h are placeholders until the board schematic is fixed.
 * Keep them explicit here so a silent change in the SDK cannot move our pins.
 *
 * SPD_BOARD_* are our own names, deliberately NOT PICO_DEFAULT_*, so that no
 * SDK code path starts using them by accident before the pinout is settled.
 */
#define SPD_BOARD_VERSION_MAJOR 0
#define SPD_BOARD_VERSION_MINOR 1

/* TODO(schematic): replace 0xFF (= unassigned) with real GPIO numbers. */
#define SPD_BOARD_PIN_UNASSIGNED 0xFF
#define SPD_BOARD_LCD_SCK    SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_LCD_MOSI   SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_LCD_CS     SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_LCD_DC     SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_LCD_RST    SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_TOUCH_SDA  SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_TOUCH_SCL  SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_TOUCH_IRQ  SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_SD_CLK     SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_SD_CMD     SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_SD_D0      SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_SD_D1      SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_SD_D2      SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_SD_D3      SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_I2S_DATA   SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_I2S_BCLK   SPD_BOARD_PIN_UNASSIGNED
#define SPD_BOARD_I2S_LRCK   SPD_BOARD_PIN_UNASSIGNED

/* PSRAM: 8 MB external QSPI PSRAM, not present on any reference board, so the
 * SDK has no notion of it. These are ours, consumed by the rp2350 backend. */
#define SPD_BOARD_PSRAM_SIZE_BYTES (8u * 1024u * 1024u)
#define SPD_BOARD_PSRAM_CS         SPD_BOARD_PIN_UNASSIGNED

/* Native panel geometry, duplicated from hal.h on purpose: the linker script
 * and DMA setup need it at preprocessor time, before any C++ header is
 * considered. Keep in sync with HAL_DISPLAY_W/H. */
#define SPD_BOARD_DISPLAY_W 480
#define SPD_BOARD_DISPLAY_H 320

#endif /* _BOARDS_SPD_RP2350_H */
