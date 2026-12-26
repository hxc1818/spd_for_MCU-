# CI artifacts (generated)

Rewritten by every push of the `pc` and `pico` workflows.
Read `report.md` first; `status.json` is the machine-readable form.
Do not branch from this ref - it has no history by design.

| path | meaning |
| --- | --- |
| `report.md` | summary derived from BOTH workflows' results, always written |
| `status.json` | machine readable outcomes |
| `pc/spd_pc` | linux desktop binary, only when that build succeeded |
| `pc/build.log` | configure + build log |
| `pc/ctest.log` | ctest output |
| `pc-windows/spd_pc.exe` | windows desktop binary, only when that build succeeded |
| `pc-windows/*.dll` | SDL2 + mingw runtime DLLs the exe needs |
| `pc-windows/README.txt` | how to run the windows build |
| `pc-windows/build.log` | configure + build log |
| `pico/spd_pico.uf2` | firmware, only when that build succeeded |
| `pico/spd_pico.elf` | firmware ELF |
| `pico/size.txt` | arm-none-eabi-size output |
| `pico/build.log` | configure + build log |
