// Last-resort HAL used only when neither src/hal/pc_sdl2/ nor the headless
// stub in tests/hal/ provides a backend, so that spd_pc always links.
//
// IMPORTANT (CI regression fix): this file must INCLUDE hal.h and never
// hand-write its own declarations. An earlier version declared the functions
// itself with extern "C" while hal.h declared them with C++ linkage, which
// produced "conflicting declaration ... with 'C' linkage" / "ambiguating new
// declaration" at compile time. Including the real header means the linkage
// and the signatures are whatever the header says, always.
//
// Note on linkage: a definition that follows a prior declaration inherits that
// declaration's linkage, so this compiles correctly whether hal.h wraps its
// declarations in extern "C" or not.

#include "hal/hal.h"

#include <cstdint>

int hal_display_init(int, int) { return HAL_OK; }

void hal_display_shutdown(void) {}

void hal_display_caps(HalDisplayCaps* out) {
    if (!out) {
        return;
    }
    out->width = HAL_DISPLAY_W;
    out->height = HAL_DISPLAY_H;
    out->target_fps = 30;
    out->band_height = HAL_DISPLAY_H;
    out->full_frame = 0;
    out->supports_vsync = 0;
    out->pixel_format = HAL_PF_RGB565;
    out->preferred_scale = 1;
}

int hal_display_commit_band(int, int, const uint16_t*) { return HAL_OK; }

int hal_display_present(void) { return HAL_OK; }

uint64_t hal_time_ms(void) { return 0; }

const char* hal_backend_name(void) { return "noop-anchor"; }
