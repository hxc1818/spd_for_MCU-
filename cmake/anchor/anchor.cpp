// Build anchor: guarantees spd_core always has at least one translation unit.
// Defines nothing that any worker's code can collide with.
namespace spd {
namespace build {
const char* anchor() { return "spd_core-anchor"; }
}  // namespace build
}  // namespace spd
