// Fallback entry point used only when SDL2 is not installed.
// Lets the tree configure, build and run ctest on a bare machine.
#include <cstdio>

int main() {
    std::fprintf(stderr,
        "spd_pc was configured WITHOUT SDL2 support (stub binary).\n"
        "Install SDL2 and re-run cmake to get the real desktop build:\n"
        "  Debian/Ubuntu : sudo apt-get install libsdl2-dev\n"
        "  macOS         : brew install sdl2\n"
        "  Windows       : -DSDL2_DIR=<path-to>/lib/cmake/SDL2\n");
    return 2;
}
