/* rp2350 HAL backend - display, input, lifecycle and backend identity.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * See pico_hal.h for the backend contract. This TU owns hal.h groups 1 and 2
 * plus the lifecycle helpers; audio/files/time live in the sibling TUs.
 *
 * Pico-sdk headers are pulled in only when they exist (__has_include), so the
 * desktop configure never needs the SDK and this file still compiles on a host
 * as the documented fallback path.
 */
#include "hal/rp2350/pico_hal.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#if __has_include("pico/stdlib.h")
#define SPD_PICO_HAVE_SDK 1
#include "pico/stdlib.h"
#if __has_include("hardware/gpio.h")
#define SPD_PICO_HAVE_GPIO 1
#include "hardware/gpio.h"
#endif
#if __has_include("hardware/spi.h")
#define SPD_PICO_HAVE_SPI 1
#include "hardware/spi.h"
#endif
#if __has_include("pico/time.h")
#include "pico/time.h"
#endif
#endif

/* Board pin map. The board header is only usable next to the SDK (it inherits
 * from the stock pico2 header); on a host build the pins are simply unassigned,
 * which turns every hardware path below into its documented fallback. The pin
 * table itself lives in board_pins.h so it is the same on both. */
#if defined(SPD_PICO_HAVE_SDK) && __has_include("spd_rp2350.h")
#include "spd_rp2350.h"
#endif
#include "hal/rp2350/board_pins.h"

namespace {

/* ======================================================================
 * Display - banded RGB565 framebuffer, SPI DCS panel when the pins are wired.
 * ====================================================================== */

uint16_t* g_fb = nullptr;
int g_disp_w = HAL_DISPLAY_W;
int g_disp_h = HAL_DISPLAY_H;
int g_disp_init = 0;
int g_panel = 0;  /* 1 only when a real SPI panel is driven */

#if defined(SPD_PICO_HAVE_SPI)
const int kPanelPinsAssigned = SPD_BOARD_LCD_WIRED;

spi_inst_t* const kPanelSpi = (SPD_BOARD_LCD_SPI == 1) ? spi1 : spi0;
const unsigned int kPanelBaud = 40u * 1000u * 1000u;

void panel_select(int selected) {
	gpio_put(SPD_BOARD_LCD_CS, selected ? 0 : 1);
}

void panel_cmd(uint8_t command, const uint8_t* data, size_t len) {
	panel_select(1);
	gpio_put(SPD_BOARD_LCD_DC, 0);
	spi_write_blocking(kPanelSpi, &command, 1);
	if (data != nullptr && len > 0) {
		gpio_put(SPD_BOARD_LCD_DC, 1);
		spi_write_blocking(kPanelSpi, data, len);
	}
	panel_select(0);
}

void panel_window(int x0, int y0, int x1, int y1) {
	uint8_t col[4] = { (uint8_t)(x0 >> 8), (uint8_t)(x0 & 0xFF),
	                   (uint8_t)(x1 >> 8), (uint8_t)(x1 & 0xFF) };
	uint8_t row[4] = { (uint8_t)(y0 >> 8), (uint8_t)(y0 & 0xFF),
	                   (uint8_t)(y1 >> 8), (uint8_t)(y1 & 0xFF) };
	panel_cmd(0x2A, col, sizeof(col));
	panel_cmd(0x2B, row, sizeof(row));
	panel_cmd(0x2C, nullptr, 0);
}

bool panel_init(void) {
	if (!kPanelPinsAssigned) return false;

	gpio_init(SPD_BOARD_LCD_CS);
	gpio_set_dir(SPD_BOARD_LCD_CS, GPIO_OUT);
	gpio_put(SPD_BOARD_LCD_CS, 1);
	gpio_init(SPD_BOARD_LCD_DC);
	gpio_set_dir(SPD_BOARD_LCD_DC, GPIO_OUT);
	gpio_put(SPD_BOARD_LCD_DC, 1);
	if (SPD_BOARD_LCD_RST != SPD_BOARD_PIN_UNASSIGNED) {
		gpio_init(SPD_BOARD_LCD_RST);
		gpio_set_dir(SPD_BOARD_LCD_RST, GPIO_OUT);
		gpio_put(SPD_BOARD_LCD_RST, 1);
	}

	spi_init(kPanelSpi, kPanelBaud);
	gpio_set_function(SPD_BOARD_LCD_SCK, GPIO_FUNC_SPI);
	gpio_set_function(SPD_BOARD_LCD_MOSI, GPIO_FUNC_SPI);
	spi_set_format(kPanelSpi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

	if (SPD_BOARD_LCD_RST != SPD_BOARD_PIN_UNASSIGNED) {
		gpio_put(SPD_BOARD_LCD_RST, 0);
		sleep_ms(20);
		gpio_put(SPD_BOARD_LCD_RST, 1);
		sleep_ms(120);
	}

	panel_cmd(0x01, nullptr, 0);  /* soft reset */
	sleep_ms(120);
	panel_cmd(0x11, nullptr, 0);  /* sleep out */
	sleep_ms(120);
	const uint8_t pixel_format = 0x55;  /* 16 bits per pixel */
	panel_cmd(0x3A, &pixel_format, 1);
	const uint8_t madctl = 0x48;  /* landscape, BGR order */
	panel_cmd(0x36, &madctl, 1);
	panel_cmd(0x29, nullptr, 0);  /* display on */
	sleep_ms(20);

	/* Backlight last: on only once the panel has a valid image. Optional -
	 * many modules tie BL high, so an unassigned pin is not an error. */
	if (SPD_BOARD_LCD_BL != SPD_BOARD_PIN_UNASSIGNED) {
		gpio_init(SPD_BOARD_LCD_BL);
		gpio_set_dir(SPD_BOARD_LCD_BL, GPIO_OUT);
		gpio_put(SPD_BOARD_LCD_BL, 1);
	}

	g_panel = 1;
	return true;
}

void panel_write_band(int y0, int y1, const uint16_t* rgb565) {
	if (!g_panel) return;
	panel_window(0, y0, g_disp_w - 1, y1 - 1);
	panel_select(1);
	gpio_put(SPD_BOARD_LCD_DC, 1);
	/* The panel expects big-endian RGB565; one row is a stack-sized buffer. */
	uint8_t line[HAL_DISPLAY_W * 2];
	const int rows = y1 - y0;
	for (int y = 0; y < rows; ++y) {
		const uint16_t* src = rgb565 + (size_t)y * (size_t)g_disp_w;
		for (int x = 0; x < g_disp_w; ++x) {
			line[x * 2] = (uint8_t)(src[x] >> 8);
			line[x * 2 + 1] = (uint8_t)(src[x] & 0xFF);
		}
		spi_write_blocking(kPanelSpi, line, (size_t)g_disp_w * 2);
	}
	panel_select(0);
}
#endif /* SPD_PICO_HAVE_SPI */

/* ======================================================================
 * Input - the same latched-edge queue as pc_sdl2, fed by GPIO bindings or by
 * hal_input_push_action/pointer/scroll (touch driver, replay, tests).
 * ====================================================================== */

const int kQueueCap = 32;
int g_queue[kQueueCap];
int g_qhead = 0;
int g_qtail = 0;

uint32_t g_held = 0;
uint32_t g_release_pending = 0;
uint8_t g_action_refs[HAL_ACT_COUNT];
HalPointer g_ptr = { -1, -1, 0, 0, 0, 0 };
float g_scroll_x = 0.0f;
float g_scroll_y = 0.0f;
int g_quit = 0;

const int kMaxBindings = 24;
struct PinBinding {
	int gpio;
	int action;
	uint8_t was_down;
};
PinBinding g_bindings[kMaxBindings];
int g_binding_count = 0;

void queue_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return;
	const int next = (g_qtail + 1) % kQueueCap;
	if (next == g_qhead) return;  /* ring full: drop the newest press */
	g_queue[g_qtail] = action;
	g_qtail = next;
}

void press_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return;
	g_action_refs[action]++;
	g_held |= (1u << action);
	queue_action(action);
}

void release_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return;
	if (g_action_refs[action] > 0) g_action_refs[action]--;
	if (g_action_refs[action] == 0) {
		g_held &= ~(1u << action);
		g_release_pending |= (1u << action);
	}
}

bool gpio_down(int gpio) {
#if defined(SPD_PICO_HAVE_GPIO)
	return gpio_get(gpio) != 0;
#else
	(void)gpio;
	return false;
#endif
}

void poll_bindings(void) {
	for (int i = 0; i < g_binding_count; ++i) {
		PinBinding& binding = g_bindings[i];
		const bool down = gpio_down(binding.gpio);
		if (down && !binding.was_down) press_action(binding.action);
		if (!down && binding.was_down) release_action(binding.action);
		binding.was_down = down ? 1u : 0u;
	}
}

/* One "name=pin" field of the board report; the sentinel prints as "--". */
void report_pin(const char* name, int pin) {
	if (pin == SPD_BOARD_PIN_UNASSIGNED) {
		std::fprintf(stderr, " %s=--", name);
	} else {
		std::fprintf(stderr, " %s=%d", name, pin);
	}
}

}  /* namespace */

/* ======================================================================
 * Display
 * ====================================================================== */

int hal_display_init(int w, int h) {
	if (w <= 0 || h <= 0) return HAL_ERR_INVAL;
	if (g_disp_init) hal_display_shutdown();

	g_disp_w = w;
	g_disp_h = h;
	/* PICO-13 allocation exception: the single large, long-lived allocation.
	 * w*h*2 B - 300 KiB at the native 480x320, 307200 of the RP2350's 520 KiB
	 * SRAM (57.7%). Heap-allocated (not a static array) so it has an explicit
	 * NOMEM path, costs nothing while the display is shut down, and can move
	 * to the board's 8 MB PSRAM later. Never touched from a per-frame path. */
	g_fb = (uint16_t*)calloc((size_t)w * (size_t)h, sizeof(uint16_t));
	if (g_fb == nullptr) {
		g_disp_w = HAL_DISPLAY_W;
		g_disp_h = HAL_DISPLAY_H;
		return HAL_ERR_NOMEM;
	}
	g_disp_init = 1;

#if defined(SPD_PICO_HAVE_SPI)
	if (!SPD_BOARD_LCD_WIRED) {
		/* A framebuffer nobody can see is a silent no-op, not a working
		 * display: refuse to report success on the target. */
		std::fprintf(stderr,
		             "[rp2350] FATAL: LCD pins (SCK/MOSI/CS/DC) are unassigned"
		             " in the board pin map - no panel to draw on."
		             " See docs/RP2350.md.\n");
		hal_display_shutdown();
		return HAL_ERR_UNSUPPORTED;
	}
	if (SPD_BOARD_LCD_SPI != 0 && SPD_BOARD_LCD_SPI != 1) {
		std::fprintf(stderr,
		             "[rp2350] FATAL: SPD_BOARD_LCD_SPI is unassigned"
		             " (0 = spi0, 1 = spi1) - cannot drive the panel."
		             " See docs/RP2350.md.\n");
		hal_display_shutdown();
		return HAL_ERR_UNSUPPORTED;
	}
	panel_init();
#else
	std::fprintf(stderr,
	             "[rp2350] pico-sdk SPI not available - framebuffer only\n");
#endif
	return HAL_OK;
}

void hal_display_shutdown(void) {
	free(g_fb);  /* pairs with the PICO-13 framebuffer calloc in init */
	g_fb = nullptr;
	g_disp_init = 0;
	g_panel = 0;
	g_disp_w = HAL_DISPLAY_W;
	g_disp_h = HAL_DISPLAY_H;
}

void hal_display_caps(HalDisplayCaps* out) {
	if (out == nullptr) return;
	memset(out, 0, sizeof(*out));
	out->width = g_disp_w;
	out->height = g_disp_h;
	out->target_fps = 60;
	out->band_height = g_disp_h;
	out->full_frame = 1;
	out->supports_vsync = 0;
	out->pixel_format = HAL_PF_RGB565;
	out->preferred_scale = 1;
}

int hal_display_commit_band(int y0, int y1, const uint16_t* rgb565) {
	if (!g_disp_init || g_fb == nullptr) return HAL_ERR_UNSUPPORTED;
	if (y0 < 0 || y1 > g_disp_h || y0 >= y1 || rgb565 == nullptr) {
		return HAL_ERR_INVAL;
	}
	memcpy(g_fb + (size_t)y0 * (size_t)g_disp_w, rgb565,
	       (size_t)(y1 - y0) * (size_t)g_disp_w * sizeof(uint16_t));
#if defined(SPD_PICO_HAVE_SPI)
	panel_write_band(y0, y1, rgb565);
#endif
	return HAL_OK;
}

int hal_display_commit_frame(const uint16_t* rgb565) {
	if (!g_disp_init) return HAL_ERR_UNSUPPORTED;
	return hal_display_commit_band(0, g_disp_h, rgb565);
}

int hal_display_present(void) {
	if (!g_disp_init) return HAL_ERR_UNSUPPORTED;
	/* The panel (when wired) is written inside commit_band, so there is
	 * nothing left to present - hal.h documents this rp2350 outcome. With no
	 * panel the framebuffer is already the final store. */
	(void)g_panel;
	return HAL_ERR_UNSUPPORTED;
}

void hal_display_invalidate(int y0, int y1) {
	(void)y0;
	(void)y1;  /* no double buffering: the panel shows every commit */
}

/* ======================================================================
 * Input
 * ====================================================================== */

int spd::pico::input_bind_gpio(int gpio, int action) {
	if (gpio < 0 || gpio > SPD_BOARD_PIN_MAX ||
	    action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) {
		return HAL_ERR_INVAL;
	}
	for (int i = 0; i < g_binding_count; ++i) {
		if (g_bindings[i].gpio == gpio) {
			g_bindings[i].action = action;
			return HAL_OK;
		}
	}
	if (g_binding_count >= kMaxBindings) return HAL_ERR_NOSPACE;
	PinBinding& binding = g_bindings[g_binding_count++];
	binding.gpio = gpio;
	binding.action = action;
	binding.was_down = 0;
#if defined(SPD_PICO_HAVE_GPIO)
	gpio_init(gpio);
	gpio_set_dir(gpio, GPIO_IN);
	gpio_pull_up(gpio);
#endif
	return HAL_OK;
}

int hal_input_poll(HalInputState* out) {
	if (out == nullptr) return HAL_ERR_INVAL;
	memset(out, 0, sizeof(*out));

	poll_bindings();

	int n = 0;
	while (g_qhead != g_qtail && n < 8) {
		const int action = g_queue[g_qhead];
		g_qhead = (g_qhead + 1) % kQueueCap;
		if (action > HAL_ACT_NONE && action < HAL_ACT_COUNT) {
			out->pressed[n++] = (uint8_t)action;
		}
	}
	out->pressed_count = n;

	const uint32_t held = g_held | g_release_pending;
	out->held = held;
	g_release_pending = 0;
	out->pointer = g_ptr;
	g_ptr.pressed = 0;
	g_ptr.released = 0;

	out->scroll_x = g_scroll_x;
	out->scroll_y = g_scroll_y;
	g_scroll_x = 0.0f;
	g_scroll_y = 0.0f;

	int dx = 0;
	int dy = 0;
	if (held & (1u << HAL_ACT_N)) dy -= 1;
	if (held & (1u << HAL_ACT_S)) dy += 1;
	if (held & (1u << HAL_ACT_W)) dx -= 1;
	if (held & (1u << HAL_ACT_E)) dx += 1;
	int direction = HAL_ACT_NONE;
	if (dy < 0 && dx < 0) direction = HAL_ACT_NW;
	else if (dy < 0 && dx > 0) direction = HAL_ACT_NE;
	else if (dy > 0 && dx < 0) direction = HAL_ACT_SW;
	else if (dy > 0 && dx > 0) direction = HAL_ACT_SE;
	else if (dy < 0) direction = HAL_ACT_N;
	else if (dy > 0) direction = HAL_ACT_S;
	else if (dx < 0) direction = HAL_ACT_W;
	else if (dx > 0) direction = HAL_ACT_E;
	out->direction = (uint8_t)direction;

	out->quit_requested = (uint8_t)(g_quit != 0);
	g_quit = 0;
	return n;
}

int hal_input_push_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) {
		return HAL_ERR_INVAL;
	}
	const int next = (g_qtail + 1) % kQueueCap;
	if (next == g_qhead) return HAL_ERR_NOSPACE;
	g_queue[g_qtail] = action;
	g_qtail = next;
	return HAL_OK;
}

int hal_input_push_pointer(int x, int y, int down, int pressed, int released) {
	g_ptr.x = (int16_t)x;
	g_ptr.y = (int16_t)y;
	g_ptr.down = (uint8_t)(down ? 1 : 0);
	if (pressed) g_ptr.pressed = 1;
	if (released) g_ptr.released = 1;
	return HAL_OK;
}

int hal_input_push_scroll(float x, float y) {
	g_scroll_x += x;
	g_scroll_y += y;
	return HAL_OK;
}

const char* hal_action_name(int action) {
	static const char* const kNames[HAL_ACT_COUNT] = {
		"none",
		"n", "s", "e", "w", "nw", "ne", "sw", "se",
		"wait_or_pickup",
		"inventory",
		"quickslot_1", "quickslot_2", "quickslot_3",
		"quickslot_4", "quickslot_5", "quickslot_6",
		"examine", "rest",
		"back", "confirm", "confirm_alt", "cycle",
		"zoom_in", "zoom_out", "hero_info", "journal", "menu",
		"tag_attack", "tag_action", "tag_loot", "tag_resume"
	};
	if (action < 0 || action >= HAL_ACT_COUNT) return "invalid";
	return kNames[action];
}

/* ======================================================================
 * Lifecycle + identity
 * ====================================================================== */

void spd::pico::board_report(void) {
	std::fprintf(stderr,
	             "[rp2350] board pin map (0x%02X = unassigned, see"
	             " src/hal/rp2350/board_pins.h):\n",
	             SPD_BOARD_PIN_UNASSIGNED);
	std::fprintf(stderr, "  LCD  :%s",
	             SPD_BOARD_LCD_WIRED ? "" : " UNASSIGNED");
	report_pin("sck", SPD_BOARD_LCD_SCK);
	report_pin("mosi", SPD_BOARD_LCD_MOSI);
	report_pin("cs", SPD_BOARD_LCD_CS);
	report_pin("dc", SPD_BOARD_LCD_DC);
	report_pin("rst", SPD_BOARD_LCD_RST);
	report_pin("bl", SPD_BOARD_LCD_BL);
	report_pin("spi", SPD_BOARD_LCD_SPI);
	std::fprintf(stderr, "\n  TOUCH:%s",
	             SPD_BOARD_TOUCH_WIRED ? "" : " UNASSIGNED");
	report_pin("sda", SPD_BOARD_TOUCH_SDA);
	report_pin("scl", SPD_BOARD_TOUCH_SCL);
	report_pin("irq", SPD_BOARD_TOUCH_IRQ);
	std::fprintf(stderr, "\n  SD   :%s",
	             SPD_BOARD_SD_WIRED ? "" : " UNASSIGNED");
	report_pin("clk", SPD_BOARD_SD_CLK);
	report_pin("cmd", SPD_BOARD_SD_CMD);
	report_pin("d0", SPD_BOARD_SD_D0);
	report_pin("d1", SPD_BOARD_SD_D1);
	report_pin("d2", SPD_BOARD_SD_D2);
	report_pin("d3", SPD_BOARD_SD_D3);
	std::fprintf(stderr, "\n  I2S  :%s",
	             SPD_BOARD_I2S_WIRED ? "" : " UNASSIGNED");
	report_pin("data", SPD_BOARD_I2S_DATA);
	report_pin("bclk", SPD_BOARD_I2S_BCLK);
	report_pin("lrck", SPD_BOARD_I2S_LRCK);
	std::fprintf(stderr, "\n  PSRAM:%s",
	             SPD_BOARD_PSRAM_WIRED ? "" : " UNASSIGNED");
	report_pin("cs", SPD_BOARD_PSRAM_CS);
	std::fprintf(stderr, "\n");
}

int hal_init_all(int w, int h) {
	spd::pico::board_report();
	int rc = hal_files_init();
	if (rc != HAL_OK) return rc;
	rc = hal_display_init(w, h);
	if (rc != HAL_OK) return rc;
	hal_audio_set_enabled(1);
	return HAL_OK;
}

void hal_shutdown_all(void) {
	hal_audio_shutdown();
	hal_files_shutdown();
	hal_display_shutdown();
}

const char* hal_backend_name(void) { return "rp2350"; }
