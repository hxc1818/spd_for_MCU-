# Post-project configuration: runs AFTER project() has resolved the compiler
# and, if the RP2350 SDK is in play, after the ARM toolchain file has run.
#
# These two steps deliberately live here rather than in spd_options.cmake:
#
#  * the float-determinism guard must inspect CMAKE_CXX_FLAGS_* as the
#    toolchain file left them, so it has to run after project(). Running it
#    pre-project would inspect empty variables and let a toolchain-injected
#    -ffast-math through.
#  * the per-config optimisation levels must be applied after the toolchain
#    file, or it would overwrite them.

include_guard(GLOBAL)

# 1. Refuse to build with non-deterministic float semantics.
spd_assert_float_determinism()

# 2. Debug / Release optimisation levels.
spd_set_config_flags()
