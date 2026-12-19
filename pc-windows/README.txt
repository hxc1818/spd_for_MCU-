spd_pc.exe - Windows x86_64 desktop build (MinGW-w64 / UCRT64)

Run: double-click spd_pc.exe, or in a terminal: spd_pc.exe

Requirements:
  - Windows 10 or newer, x86_64.
  - EVERY file in this directory must stay next to spd_pc.exe.
    These DLLs ship with it (static imports + runtime loads):
      libgcc_s_seh-1.dll
      libiconv-2.dll
      libstdc++-6.dll
      libwinpthread-1.dll
      SDL2.dll
      SDL3.dll

  SDL2.dll is sdl2-compat, a compatibility layer over SDL3.
  SDL3.dll is loaded at RUNTIME (LoadLibrary), not through the
  import table, so it is shipped explicitly. Both are required.
  No SDL or MinGW installation is needed on this machine.

Built by the pc workflow from commit f2d93cdfef66a55194df00dcb2b578a35a3c7a68.
