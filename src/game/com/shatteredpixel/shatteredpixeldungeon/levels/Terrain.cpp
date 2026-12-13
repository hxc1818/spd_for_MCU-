// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.Terrain
// (SPN v4.0.3). See Terrain.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

namespace {

// Java: the static { } initialiser of flags (Terrain.java:83-129). `{}`
// zero-fills the array first, exactly like `new int[256]`, so only the ids
// Java assigns need a line. Kept in Java's assignment order so a diff against
// Terrain.java is a line-by-line read.
constexpr std::array<int32_t, 256> makeFlags() {
	std::array<int32_t, 256> f{};
	f[Terrain::CHASM] = Terrain::AVOID | Terrain::PIT;
	f[Terrain::EMPTY] = Terrain::PASSABLE;
	f[Terrain::GRASS] = Terrain::PASSABLE | Terrain::FLAMABLE;
	f[Terrain::EMPTY_WELL] = Terrain::PASSABLE;
	f[Terrain::WATER] = Terrain::PASSABLE | Terrain::LIQUID;
	f[Terrain::WALL] = Terrain::LOS_BLOCKING | Terrain::SOLID;
	f[Terrain::DOOR] = Terrain::PASSABLE | Terrain::LOS_BLOCKING |
	                   Terrain::FLAMABLE | Terrain::SOLID;
	f[Terrain::OPEN_DOOR] = Terrain::PASSABLE | Terrain::FLAMABLE;
	f[Terrain::ENTRANCE] = Terrain::PASSABLE;
	f[Terrain::ENTRANCE_SP] = f[Terrain::ENTRANCE];
	f[Terrain::EXIT] = Terrain::PASSABLE;
	f[Terrain::EMBERS] = Terrain::PASSABLE;
	f[Terrain::LOCKED_DOOR] = Terrain::LOS_BLOCKING | Terrain::SOLID;
	f[Terrain::HERO_LKD_DR] = f[Terrain::LOCKED_DOOR];
	f[Terrain::CRYSTAL_DOOR] = Terrain::SOLID;
	f[Terrain::PEDESTAL] = Terrain::PASSABLE;
	f[Terrain::WALL_DECO] = f[Terrain::WALL];
	f[Terrain::BARRICADE] =
	    Terrain::FLAMABLE | Terrain::SOLID | Terrain::LOS_BLOCKING;
	f[Terrain::EMPTY_SP] = f[Terrain::EMPTY];
	f[Terrain::HIGH_GRASS] =
	    Terrain::PASSABLE | Terrain::LOS_BLOCKING | Terrain::FLAMABLE;
	f[Terrain::FURROWED_GRASS] = f[Terrain::HIGH_GRASS];

	f[Terrain::SECRET_DOOR] = f[Terrain::WALL] | Terrain::SECRET;
	f[Terrain::SECRET_TRAP] = f[Terrain::EMPTY] | Terrain::SECRET;
	f[Terrain::TRAP] = Terrain::AVOID;
	f[Terrain::INACTIVE_TRAP] = f[Terrain::EMPTY];

	f[Terrain::EMPTY_DECO] = f[Terrain::EMPTY];
	f[Terrain::LOCKED_EXIT] = Terrain::SOLID;
	f[Terrain::UNLOCKED_EXIT] = Terrain::PASSABLE;
	f[Terrain::WELL] = Terrain::AVOID;
	f[Terrain::BOOKSHELF] = f[Terrain::BARRICADE];
	f[Terrain::ALCHEMY] = Terrain::SOLID;

	f[Terrain::CUSTOM_DECO_EMPTY] = f[Terrain::EMPTY];
	f[Terrain::CUSTOM_DECO] = Terrain::SOLID;
	f[Terrain::CUSTOM_DECO_WTR] = Terrain::SOLID;
	f[Terrain::STATUE] = Terrain::SOLID;
	f[Terrain::STATUE_SP] = f[Terrain::STATUE];

	f[Terrain::REGION_DECO] = f[Terrain::STATUE];
	f[Terrain::REGION_DECO_ALT] = f[Terrain::STATUE_SP];
	f[Terrain::MINE_CRYSTAL] = Terrain::SOLID;
	f[Terrain::MINE_BOULDER] = Terrain::SOLID;

	return f;
}

}  // namespace

// Java: class-load initialisation. makeFlags() is constexpr, so this is
// constant initialisation -- no static-init-order hazard for other TUs.
const std::array<int32_t, 256> Terrain::flags = makeFlags();

// Java: discover (:131-140). Secret terrain reveals as its non-secret id;
// everything else is its own id (the default branch).
int32_t Terrain::discover(int32_t terr) {
	switch (terr) {
	case SECRET_DOOR:
		return DOOR;
	case SECRET_TRAP:
		return TRAP;
	default:
		return terr;
	}
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
