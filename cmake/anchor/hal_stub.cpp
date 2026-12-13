// Fallback HAL used only when src/hal/pc_sdl2/ is empty (no SDL2 backend yet).
// Provides a no-op display so spd_pc still links. Deliberately guarded with
// __has_include: hal.h is owned by the HAL worker and may not exist yet.
#if __has_include("hal/hal.h")
#include "hal/hal.h"
#define SPD_HAVE_HAL_H 1
#endif

#include <cstdio>

#ifdef SPD_HAVE_HAL_H
extern "C" {
int hal_display_init(int, int) { return 0; }
void hal_display_commit_band(int, int, const unsigned short*) {}
int hal_time_ms(void) { return 0; }
}
#endif

namespace spd {
namespace build {
void hal_stub_anchor() {
    std::fputs("", stderr);
}
}  // namespace build
}  // namespace spd
