// SPD-MCU -- port of ...levels.PrisonBossLevel (SPN v4.0.3).
// See PrisonBossLevel.h for the scope, the shadows and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonBossLevel.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TenguDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::noosa::Tilemap;
using spd::game::com::watabou::noosa::tweeners::AlphaTweener;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

namespace {

// ---------------------------------------------------------------------------
// Dotted Java class names (the -fno-rtti class identity).
// ---------------------------------------------------------------------------

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel";
const char* const kTengu =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu";

// Dependencies named by dotted name only (never included because they do not
// exist in this build).
const char* const kIronKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey";
const char* const kCircleBack =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang$CircleBack";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.PinCushion";

// Java: progress()'s anonymous Callback (:559-569) -- end the music once the
// 5s fade-out completes.
class EndMusicCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	void call() override { Music::instance().end(); }
};

// Ported classes this file names as strings / through templates.
const char* const kBomb =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kBombItem =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility$"
	"BombItem";
const char* const kShockerItem =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$ShockerAbility$"
	"ShockerItem";
const char* const kStormCloud =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kDoom =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// The nested CustomTilemap visuals (:779-988), registered at the end of this
// file under these exact JVM binary names.
const char* const kFadingTraps =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$"
	"FadingTraps";
const char* const kExitVisual =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$"
	"ExitVisual";
const char* const kExitVisualWalls =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$"
	"ExitVisualWalls";

// ---------------------------------------------------------------------------
// Save keys, Java's spelling verbatim (:117-120).
// ---------------------------------------------------------------------------

const char* const STATE = "state";
const char* const TENGU = "tengu";
const char* const STORED_ITEMS = "storeditems";
const char* const TRIGGERED = "triggered";

// Java's State.values() names, declaration order (:81-87).
const std::array<const char*, 5> kStateNames = {"START", "FIGHT_START",
                                                "FIGHT_PAUSE", "FIGHT_ARENA",
                                                "WON"};

// ---------------------------------------------------------------------------
// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// these classes are named here only through a dotted string or a template, so
// without a real reference their .cpp.obj (and its SPD_REGISTER_CLASS
// initialiser) would be dropped from a static link. The lambdas are never
// invoked; the volatile read at each use site keeps them alive.
// ---------------------------------------------------------------------------

spd::Ref<actors::buffs::Doom> (*volatile const kLinkDoom)() = []() {
	return spd::makeRef<actors::buffs::Doom>();
};
spd::Ref<actors::buffs::LockedFloor> (*volatile const kLinkLockedFloor)() = []() {
	return spd::makeRef<actors::buffs::LockedFloor>();
};
spd::Ref<actors::blobs::Regrowth> (*volatile const kLinkRegrowth)() = []() {
	return spd::makeRef<actors::blobs::Regrowth>();
};
spd::Ref<actors::blobs::StormCloud> (*volatile const kLinkStormCloud)() = []() {
	return spd::makeRef<actors::blobs::StormCloud>();
};
spd::Ref<items::bombs::Bomb> (*volatile const kLinkBomb)() = []() {
	return spd::makeRef<items::bombs::Bomb>();
};

// ---------------------------------------------------------------------------
// Shared helpers.
// ---------------------------------------------------------------------------

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences Java does (it NPEs on null; the
// port refuses loudly instead of touching a null Ref).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Dungeon.hero for the direct dereferences Java does. Dungeon::heroChar() is
// the port's Char-level view (it honours the test provider).
actors::Char& heroOrThrow(const char* method) {
	actors::Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", method);
	}
	return *hero;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A char without a
// shared owner cannot yield a Ref, so refuse first.
spd::Ref<actors::Char> refOf(actors::Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<actors::Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s has no shared owner, so Buff cannot take a Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// Java indexes int[]/boolean[] fields unchecked: an out-of-range cell is an
// ArrayIndexOutOfBoundsException, never undefined behaviour.
int32_t mapValue(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d outside the %d-cell map",
			where, cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

void mapSet(levels::Level& level, int32_t cell, int32_t value,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d outside the %d-cell map",
			where, cell, static_cast<int>(level.map.size()));
	}
	level.map[static_cast<size_t>(cell)] = value;
}

bool flagAt(const BoolArray& array, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d outside %d", where, cell,
		                        static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

int32_t distanceAt(const std::vector<int32_t>& distance, int32_t cell,
                   const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= distance.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d outside %d", where, cell,
		                        static_cast<int>(distance.size()));
	}
	return distance[static_cast<size_t>(cell)];
}

// Java indexes int[] unchecked: an out-of-range index is an
// ArrayIndexOutOfBoundsException, never undefined behaviour.
void javaSet(std::vector<int>& a, size_t i, int value, const char* where) {
	if (i >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where,
		                        static_cast<int>(i),
		                        static_cast<int>(a.size()));
	}
	a[i] = value;
}

// Java byte[] indexing, same rule as javaGet.
uint8_t byteAt(const uint8_t* a, size_t length, size_t i, const char* where) {
	if (i >= length) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where,
		                        static_cast<int>(i),
		                        static_cast<int>(length));
	}
	return a[i];
}

// The registry entry of a Blob class (Blob.volumeAt takes it).
const spd::Class* classOf(const char* javaName, const char* method) {
	const spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: \"%s\" is not registered (a null class would NPE)", method,
			javaName);
	}
	return cls;
}

// Messages.get(PrisonLevel.class, key): the class chain Java would walk on a
// miss (PrisonLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* prisonLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kPrisonLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel",
		&kRegularLevelClass};
	return &kPrisonLevelClass;
}

// ---------------------------------------------------------------------------
// endMap (:262-286): a private static int[] stamp, 23 rows of 14 cells, copied
// into the map from endStart down. Kept file-local like Java's private field.
// ---------------------------------------------------------------------------

constexpr int32_t END_W = Terrain::WALL;
constexpr int32_t END_D = Terrain::WALL_DECO;
constexpr int32_t END_e = Terrain::EMPTY;
constexpr int32_t END_E = Terrain::EXIT;
constexpr int32_t END_C = Terrain::CHASM;

const std::array<int32_t, 322> endMap = {{
	END_W, END_W, END_D, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_W, END_W, END_W,
	END_W, END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_W, END_W, END_W,
	END_W, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_W, END_W,
	END_W, END_W, END_W,
	END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e,
	END_e, END_W, END_W,
	END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_e,
	END_e, END_e, END_W,
	END_e, END_e, END_e, END_C, END_C, END_C, END_C, END_C, END_C, END_C, END_C,
	END_e, END_e, END_W,
	END_e, END_W, END_C, END_C, END_C, END_C, END_C, END_C, END_C, END_C, END_C,
	END_E, END_E, END_W,
	END_e, END_e, END_e, END_C, END_C, END_C, END_C, END_C, END_C, END_C, END_C,
	END_E, END_E, END_W,
	END_e, END_e, END_e, END_e, END_e, END_C, END_C, END_C, END_C, END_C, END_C,
	END_E, END_E, END_W,
	END_e, END_e, END_e, END_e, END_e, END_e, END_e, END_W, END_W, END_W, END_C,
	END_C, END_C, END_W,
	END_W, END_e, END_e, END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_C,
	END_C, END_C, END_W,
	END_W, END_e, END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_W, END_D, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_e, END_e, END_e, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
	END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W, END_W,
	END_C, END_C, END_W,
}};

// startTorches (:174-177), a private static Point[].
const std::array<Point, 7> startTorches = {
	Point(10, 2),  Point(7, 9),  Point(13, 9),  Point(7, 15),
	Point(13, 15), Point(8, 23), Point(12, 23),
};

// ExitVisual's private static byte[] render (:897-909), 11 rows of 14.
const uint8_t kExitVisualRender[] = {
	0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
	1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0,
	1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
	1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
	1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
	1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0,
	1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0,
	1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0,
	0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0,
	0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// ExitVisualWalls' private static byte[] render (:943-966), 22 rows of 14.
const uint8_t kExitVisualWallsRender[] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
	0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1,
	0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1,
	1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1,
	0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 1, 1,
	0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
};

}  // namespace

// ---------------------------------------------------------------------------
// Static geometry (:167-177, :223, :242, :260-261).
// ---------------------------------------------------------------------------

spd::game::com::watabou::utils::Rect PrisonBossLevel::entranceRoom(8, 2, 13, 8);
spd::game::com::watabou::utils::Rect PrisonBossLevel::startHallway(9, 7, 12, 24);
std::array<spd::game::com::watabou::utils::Rect, 4>
	PrisonBossLevel::startCells = {{
		Rect(5, 9, 10, 16),
		Rect(11, 9, 16, 16),
		Rect(5, 15, 10, 22),
		Rect(11, 15, 16, 22),
	}};
spd::game::com::watabou::utils::Rect PrisonBossLevel::tenguCell(6, 23, 15, 32);
spd::game::com::watabou::utils::Point PrisonBossLevel::tenguCellCenter(10, 27);
spd::game::com::watabou::utils::Point PrisonBossLevel::tenguCellDoor(10, 23);
spd::game::com::watabou::utils::Rect PrisonBossLevel::pauseSafeArea(9, 2, 12,
                                                                   12);
spd::game::com::watabou::utils::Rect PrisonBossLevel::arena(3, 1, 18, 16);
spd::game::com::watabou::utils::Point PrisonBossLevel::endStart(11, 9);
spd::game::com::watabou::utils::Point PrisonBossLevel::levelExit(22, 15);

// Java's instance initializer (:73-79).
PrisonBossLevel::PrisonBossLevel() {
	color1 = 0x6a723d;
	color2 = 0x88924c;

	// the player should be able to see all of Tengu's arena
	viewDistance = 12;

	// Java: private boolean[] triggered = new boolean[]{false,false,false,
	// false}; (:574)
	triggered.assign(4, false);
}

const char* PrisonBossLevel::javaClassName() const { return kName; }

// Java: public State state() (:103-105)
PrisonBossLevel::State PrisonBossLevel::state() const { return state_; }

// Java: @Override public void playLevelMusic() (:92-101)
void PrisonBossLevel::playLevelMusic() {
	if (state_ == State::START) {
		Music::instance().end();
	} else if (state_ == State::WON) {
		Music::instance().playTracks(
			PrisonLevel::PRISON_TRACK_LIST.data(),
			PrisonLevel::PRISON_TRACK_CHANCES.data(),
			static_cast<int>(PrisonLevel::PRISON_TRACK_LIST.size()), false);
	} else {
		Music::instance().play(Assets::Music::PRISON_BOSS, true);
	}
}

// Java: @Override public String tilesTex() (:107-110)
const char* PrisonBossLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_PRISON. nullptr is the base class's
	// safe value (PrisonLevel does the same).
	return nullptr;
}

// Java: @Override public String waterTex() (:112-115)
const char* PrisonBossLevel::waterTex() const {
	// unported: Assets.Environment.WATER_PRISON.
	return nullptr;
}

// ---------------------------------------------------------------------------
// Save format (:122-154).
// ---------------------------------------------------------------------------

// Java: @Override public void storeInBundle(Bundle bundle) (:122-129)
void PrisonBossLevel::storeInBundle(spd::Bundle& bundle) const {
	Level::storeInBundle(bundle);
	bundle.putEnum(STATE, kStateNames.data(), static_cast<int>(state_));
	bundle.putBundlable(TENGU, tengu.get());

	std::vector<spd::Bundlable*> stored;
	stored.reserve(static_cast<size_t>(storedItems.size()));
	for (const spd::Ref<items::Item>& item : storedItems) {
		if (item != nullptr) {
			stored.push_back(item.get());
		}
	}
	bundle.putCollection(STORED_ITEMS, stored);

	// std::vector<bool> has no data(); Java writes its boolean[] element by
	// element, so the exact values are copied into a plain buffer first. An
	// empty vector stands for Java's null (a missing key reads back null), and
	// put(key, null) writes nothing -- so nothing is written either.
	std::unique_ptr<bool[]> values;
	if (!triggered.empty()) {
		values.reset(new bool[triggered.size()]);
		for (size_t i = 0; i < triggered.size(); i++) {
			values[i] = triggered[i];
		}
		bundle.putBooleanArray(TRIGGERED, values.get(), triggered.size());
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:131-154)
void PrisonBossLevel::restoreFromBundle(spd::Bundle& bundle) {
	Level::restoreFromBundle(bundle);

	state_ = static_cast<State>(
		bundle.getEnum(STATE, kStateNames.data(),
	                   static_cast<int>(kStateNames.size())));

	// in some states tengu won't be in the world, in others he will be.
	if (state_ == State::START || state_ == State::FIGHT_PAUSE) {
		tengu = nullptr;
		spd::Bundlable* const raw = bundle.get(TENGU);
		if (raw != nullptr) {
			// Java's blind cast `(Tengu) bundle.get(TENGU)`; with -fno-rtti
			// the dotted class name is the check.
			if (std::strcmp(raw->javaClassName(), kTengu) != 0) {
				spd::throwJavaException(
					"ClassCastException",
					"PrisonBossLevel::restoreFromBundle: tengu is %s",
					raw->javaClassName());
			}
			// Adopt the registry-created object (Bundle hands over
			// ownership), exactly like Level's transitions.
			tengu = spd::Ref<actors::mobs::Tengu>(
				static_cast<actors::mobs::Tengu*>(raw));
		}
	} else {
		tengu = nullptr;
		for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
			if (std::strcmp(mob->javaClassName(), kTengu) == 0) {
				tengu = std::static_pointer_cast<actors::mobs::Tengu>(mob);
				break;
			}
		}
	}

	// Java appends to the field; a restore REPLACES it (an old save restored
	// twice must not double its items).
	storedItems.clear();
	for (spd::Bundlable* const raw : bundle.getCollection(STORED_ITEMS)) {
		if (raw == nullptr) {
			continue;
		}
		// Java's blind cast `(Item) item`: the collection is only ever
		// written from storedItems, which holds Items.
		storedItems.add(spd::Ref<items::Item>(static_cast<items::Item*>(raw)));
	}

	triggered = bundle.getBooleanArray(TRIGGERED);
}

// ---------------------------------------------------------------------------
// Map construction (:156-321).
// ---------------------------------------------------------------------------

// Java: @Override protected boolean build() (:156-164)
bool PrisonBossLevel::build() {
	setSize(32, 32);

	state_ = State::START;
	setMapStart();

	return true;
}

// Java: private void setMapStart() (:179-220)
void PrisonBossLevel::setMapStart() {
	transitions.add(spd::makeRef<features::LevelTransition>(
		*this, ENTRANCE_POS,
		features::LevelTransition::Type::REGULAR_ENTRANCE));

	painters::Painter::fill(*this, 0, 0, 32, 32, Terrain::WALL);

	// Start
	painters::Painter::fill(*this, entranceRoom, Terrain::WALL);
	painters::Painter::fill(*this, entranceRoom, 1, Terrain::EMPTY);
	painters::Painter::set(*this, ENTRANCE_POS, Terrain::ENTRANCE);

	painters::Painter::fill(*this, startHallway, Terrain::WALL);
	painters::Painter::fill(*this, startHallway, 1, Terrain::EMPTY);

	painters::Painter::set(*this, startHallway.left + 1, startHallway.top,
	                       Terrain::DOOR);

	for (const Rect& r : startCells) {
		painters::Painter::fill(*this, r, Terrain::WALL);
		painters::Painter::fill(*this, r, 1, Terrain::EMPTY);
	}

	painters::Painter::set(*this, startHallway.left, startHallway.top + 5,
	                       Terrain::DOOR);
	painters::Painter::set(*this, startHallway.right - 1, startHallway.top + 5,
	                       Terrain::DOOR);
	painters::Painter::set(*this, startHallway.left, startHallway.top + 11,
	                       Terrain::DOOR);
	painters::Painter::set(*this, startHallway.right - 1, startHallway.top + 11,
	                       Terrain::DOOR);

	painters::Painter::fill(*this, tenguCell, Terrain::WALL);
	painters::Painter::fill(*this, tenguCell, 1, Terrain::EMPTY);

	painters::Painter::set(*this, tenguCell.left + 4, tenguCell.top,
	                       Terrain::LOCKED_DOOR);

	for (const Point& p : startTorches) {
		painters::Painter::set(*this, p, Terrain::WALL_DECO);
	}

	addCagesToCells();

	// we set up the exit for consistently with other levels, even though it's
	// in the walls. NAME DEVIATION: Java's local `exit` would shadow exit().
	const spd::Ref<features::LevelTransition> exitTransition =
		spd::makeRef<features::LevelTransition>(
			*this, pointToCell(levelExit),
			features::LevelTransition::Type::REGULAR_EXIT);
	exitTransition->right += 2;
	exitTransition->bottom += 3;
	transitions.add(exitTransition);
}

// Java: private void setMapPause() (:225-240)
void PrisonBossLevel::setMapPause() {
	setMapStart();
	transitions.clear();

	painters::Painter::set(*this, tenguCell.left + 4, tenguCell.top,
	                       Terrain::DOOR);

	painters::Painter::fill(*this, startCells[1].left, startCells[1].top + 3, 1,
	                        7, Terrain::EMPTY);
	painters::Painter::fill(*this, startCells[1].left + 2,
	                        startCells[1].top + 2, 3, 10, Terrain::EMPTY);

	painters::Painter::fill(*this, entranceRoom, Terrain::WALL);
	painters::Painter::set(*this, startHallway.left + 1, startHallway.top,
	                       Terrain::EMPTY);
	painters::Painter::set(*this, startHallway.left + 1,
	                       startHallway.top + 1, Terrain::DOOR);

	addCagesToCells();
}

// Java: private void setMapArena() (:244-252)
void PrisonBossLevel::setMapArena() {
	transitions.clear();

	painters::Painter::fill(*this, 0, 0, 32, 32, Terrain::WALL);

	painters::Painter::fill(*this, arena, Terrain::WALL);
	painters::Painter::fillEllipse(*this, arena, 1, Terrain::EMPTY);
}

// Java: private void setMapEnd() (:288-321)
void PrisonBossLevel::setMapEnd() {
	painters::Painter::fill(*this, 0, 0, 32, 32, Terrain::WALL);

	setMapStart();

	// Java (:294-298): destroy every heap whose top item is an IronKey.
	// valueList() is a snapshot (Java allocates a new ArrayList too), so
	// destroying heaps while iterating is safe.
	for (const spd::Ref<items::Heap>& heap : heaps.valueList()) {
		if (heap == nullptr) {
			continue;
		}
		const spd::Ref<items::Item> top = heap->peek();
		if (top != nullptr && top->isInstanceOf(kIronKey)) {
			heap->destroy();
		}
	}

	// Java (:300-308):
	//   CustomTilemap vis = new ExitVisual();
	//   vis.pos(11, 10); customTiles.add(vis); GameScene.add(vis, false);
	//   vis = new ExitVisualWalls();
	//   vis.pos(11, 10); customWalls.add(vis); GameScene.add(vis, true);
	const spd::Ref<ExitVisual> exitVisual = spd::makeRef<ExitVisual>();
	exitVisual->pos(11, 10);
	customTiles.add(exitVisual);
	// GameScene.add(vis, false) would mount it in the scene's custom-tile
	// group; the M1 GameScene port has no such group (GameScene.h).

	const spd::Ref<ExitVisualWalls> exitWalls = spd::makeRef<ExitVisualWalls>();
	exitWalls->pos(11, 10);
	customWalls.add(exitWalls);
	// GameScene.add(vis, true) -- the same scene seam.

	painters::Painter::set(*this, tenguCell.left + 4, tenguCell.top,
	                       Terrain::DOOR);

	int cell = pointToCell(endStart);
	size_t i = 0;
	while (cell < length()) {
		// Java: System.arraycopy(endMap, i, map, cell, 14);
		for (int k = 0; k < 14; k++) {
			if (i >= endMap.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"PrisonBossLevel::setMapEnd: endMap index %d",
					static_cast<int>(i));
			}
			mapSet(*this, cell + k, endMap[i], "PrisonBossLevel::setMapEnd");
			i++;
		}
		cell += width();
	}

	addCagesToCells();
}

// Java: public void addCagesToCells() (:382-399)
void PrisonBossLevel::addCagesToCells() {
	Random::pushGenerator(Dungeon::seedCurDepth());
	for (int i = 0; i < 5; i++) {
		const int cell = randomPrisonCellPos();
		bool valid = false;
		for (const int32_t j : PathFinder::NEIGHBOURS4) {
			if (mapValue(*this, cell + j,
			             "PrisonBossLevel::addCagesToCells") ==
			    Terrain::WALL) {
				valid = true;
			}
		}
		if (valid) {
			painters::Painter::set(*this, cell, Terrain::REGION_DECO);
		}
	}
	Random::popGenerator();
}

// Java: private int randomPrisonCellPos() (:643-648)
int PrisonBossLevel::randomPrisonCellPos() {
	const int index = Random::Int(static_cast<int32_t>(startCells.size()));
	if (index < 0 || static_cast<size_t>(index) >= startCells.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "PrisonBossLevel::randomPrisonCellPos: %d",
		                        index);
	}
	const Rect& room = startCells[static_cast<size_t>(index)];
	// Java evaluates the x range before the y range; C++ does not order the
	// operands of `+`/`*`, so the two Random draws are sequenced explicitly.
	const int x = Random::IntRange(room.left + 1, room.right - 2);
	const int y = Random::IntRange(room.top + 1, room.bottom - 2);
	return x + width() * y;
}

// Java: public int randomTenguCellPos() (:650-653)
int PrisonBossLevel::randomTenguCellPos() {
	const int x = Random::IntRange(tenguCell.left + 1, tenguCell.right - 2);
	const int y = Random::IntRange(tenguCell.top + 1, tenguCell.bottom - 2);
	return x + width() * y;
}

// Java: public void cleanTenguCell() (:655-667)
void PrisonBossLevel::cleanTenguCell() {
	traps.clear();
	painters::Painter::fill(*this, tenguCell, 1, Terrain::EMPTY);
	buildFlagMaps();

	// Java (:661-666): for (CustomTilemap vis : customTiles.toArray(...))
	//                     if (vis instanceof FadingTraps) ...remove();
	// FadingTraps has no subclasses, so the exact class name is instanceof
	// (the DemonSpawnerRoom rule).
	for (const spd::Ref<tiles::CustomTilemap>& vis : customTiles.toArray()) {
		if (vis != nullptr &&
		    std::strcmp(vis->javaClassName(), kFadingTraps) == 0) {
			static_cast<FadingTraps*>(vis.get())->remove();
		}
	}
}

// Java: public void placeTrapsInTenguCell(float fill) (:669-729)
void PrisonBossLevel::placeTrapsInTenguCell(float fill) {
	if (tengu == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PrisonBossLevel::placeTrapsInTenguCell: tengu is null "
			"(PrisonBossLevel.java:671)");
	}
	const Point tenguPoint = cellToPoint(tengu->pos);
	const Point heroPoint =
		cellToPoint(heroOrThrow("PrisonBossLevel::placeTrapsInTenguCell").pos);

	PathFinder::setMapSize(7, 7);

	const int tenguPos = tenguPoint.x - (tenguCell.left + 1) +
	                     (tenguPoint.y - (tenguCell.top + 1)) * 7;
	const int heroPos = heroPoint.x - (tenguCell.left + 1) +
	                    (heroPoint.y - (tenguCell.top + 1)) * 7;

	BoolArray trapsPatch;

	// fill ramps up much faster during challenge, effectively 78%-90%
	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		fill = 0.675f + fill / 4.0f;
	}

	int tries = 0;
	do {
		tries++;

		if (tries >= 100) {
			tries = 0;
			fill -= 0.01f;
		}

		trapsPatch = Patch::generate(7, 7, fill, 0, false);

		PathFinder::buildDistanceMap(tenguPos,
		                             spd::game::com::watabou::utils::BArray::not_(
		                                 trapsPatch, nullptr));
		// note that the effective range of fill is 40%-90%
		// so distance to tengu starts at 3-6 tiles and scales up to 7-8 as
		// fill increases
	} while ((distanceAt(PathFinder::distance, heroPos,
	                    "PrisonBossLevel::placeTrapsInTenguCell") <
	          std::ceil(7.0 * static_cast<double>(fill))) ||
	         (distanceAt(PathFinder::distance, heroPos,
	                     "PrisonBossLevel::placeTrapsInTenguCell") >
	          std::ceil(4.0 + 4.0 * static_cast<double>(fill))));

	// Java: System.out.println(tries); -- debug output only.

	PathFinder::setMapSize(width(), height());

	for (size_t i = 0; i < trapsPatch.size(); i++) {
		if (trapsPatch[i] == 0) {
			continue;
		}
		const int x = static_cast<int>(i) % 7;
		const int y = static_cast<int>(i) / 7;
		const int cell = x + tenguCell.left + 1 +
		                 (y + tenguCell.top + 1) * width();
		if (actors::blobs::Blob::volumeAt(
			        cell, classOf(kStormCloud,
			                      "PrisonBossLevel::placeTrapsInTenguCell")) ==
		        0 &&
		    actors::blobs::Blob::volumeAt(
		        cell, classOf(kRegrowth,
		                      "PrisonBossLevel::placeTrapsInTenguCell")) <= 9 &&
		    plants.get(cell) == nullptr &&
		    actors::Actor::findChar(cell) == nullptr) {
			Level::set(cell, Terrain::SECRET_TRAP, this);
			// Java: setTrap(new TenguDartTrap().hide(), cell); -- Level::
			// setTrap is unported, so its body (:1100-1109) is reproduced
			// from the ported pieces: hide the trap, drop any existing trap,
			// set its position, store it, refresh the map.
			traps.remove(cell);
			const spd::Ref<traps::TenguDartTrap> dart =
				spd::makeRef<traps::TenguDartTrap>();
			dart->hide();
			dart->set(cell);
			traps.put(cell, dart);
			scenes::GameScene::updateMap(cell);
			// Java: CellEmitter.get(cell).burst(Speck.LIGHT, 2); -- VFX.
		}
	}

	scenes::GameScene::updateMap();

	// Java (:724-728):
	//   FadingTraps t = new FadingTraps();
	//   t.fadeDelay = 2f;
	//   t.setCoveringArea(tenguCell);
	//   GameScene.add(t, false);
	//   customTiles.add(t);
	const spd::Ref<FadingTraps> fading = spd::makeRef<FadingTraps>();
	fading->fadeDelay = 2.0f;
	fading->setCoveringArea(tenguCell);
	// GameScene.add(t, false) -- the scene seam, as in setMapEnd().
	customTiles.add(fading);

	// Linker anchors, not calls: these classes are named by dotted string.
	(void)kLinkRegrowth;
	(void)kLinkStormCloud;
}

// ---------------------------------------------------------------------------
// Creation (:597-626).
// ---------------------------------------------------------------------------

// Java: @Override protected void createMobs() (:597-600)
void PrisonBossLevel::createMobs() {
	// We want to keep track of tengu independently of other mobs, he's not
	// always in the level.
	tengu = spd::makeRef<actors::mobs::Tengu>();
}

// Java: @Override public Actor addRespawner() (:602-604) -- returns null.
// C++ SHADOW of Level::addRespawner() (non-virtual).
spd::Ref<actors::Actor> PrisonBossLevel::addRespawner() { return nullptr; }

// Java: @Override protected void createItems() (:606-626)
void PrisonBossLevel::createItems() {
	Random::pushGenerator(Random::Long());
	{
		const std::optional<spd::ArrayList<spd::Ref<items::Item>>> bonesItems =
			Bones::get();
		if (bonesItems.has_value()) {
			int pos;
			do {
				pos = randomRespawnCell(nullptr);
			} while (pos == entrance());
			for (const spd::Ref<items::Item>& i : bonesItems->vec()) {
				drop(i, pos)->setHauntedIfCursed().type =
					items::Heap::Type::REMAINS;
			}
		}
	}
	Random::popGenerator();

	int pos;
	do {
		pos = randomPrisonCellPos();
	} while (flagAt(solid, pos, "PrisonBossLevel::createItems"));

	// Java (:625): drop(new IronKey(10), pos);
	drop(spd::makeRef<items::keys::IronKey>(10), pos);
}

// ---------------------------------------------------------------------------
// Progress: the five-state machine (:408-572).
// ---------------------------------------------------------------------------

// Java: public void progress() (:408-572)
void PrisonBossLevel::progress() {
	switch (state_) {
	case State::START: {
		if (tengu == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrisonBossLevel::progress(): tengu is null "
				"(PrisonBossLevel.java:412)");
		}
		int tenguPos = pointToCell(tenguCellCenter);

		// if something is occupying Tengu's space, try to put him in an
		// adjacent cell
		if (actors::Actor::findChar(tenguPos) != nullptr) {
			std::vector<int32_t> candidates;
			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				if (actors::Actor::findChar(tenguPos + i) == nullptr) {
					candidates.push_back(tenguPos + i);
				}
			}

			if (!candidates.empty()) {
				tenguPos = *Random::element(candidates);
				// if there are no adjacent cells, wait and do nothing
			} else {
				return;
			}
		}

		seal();
		Statistics::qualifiedForBossChallengeBadge = true;
		Level::set(pointToCell(tenguCellDoor), Terrain::LOCKED_DOOR, this);
		scenes::GameScene::updateMap(pointToCell(tenguCellDoor));

		const int tenguDoorPos = pointToCell(tenguCellDoor);
		const spd::Ref<items::Heap> heap = heaps.get(tenguDoorPos);
		if (heap != nullptr) {
			// Java (:437-443): drop every item one row below, then destroy
			// the heap. Copy first: Heap::destroy() clears the list.
			const std::vector<spd::Ref<items::Item>> moved(heap->items.begin(),
			                                               heap->items.end());
			for (const spd::Ref<items::Item>& i : moved) {
				drop(i, tenguDoorPos + width());
			}
			heap->destroy();
		}

		// moves intelligent allies with the hero, preferring closer pos to
		// cell door
		const int doorPos = pointToCell(tenguCellDoor);
		actors::mobs::Mob::holdAllies(*this, doorPos);
		actors::mobs::Mob::restoreAllies(
			*this, heroOrThrow("PrisonBossLevel::progress()").pos, doorPos);

		tengu->state = tengu->HUNTING;
		tengu->pos = tenguPos;
		// Java: GameScene.add(tengu, 1) -- the scene/sprite half is
		// unported; its gameplay halves are the level-mobs bookkeeping and
		// the scheduler entry (GameScene.java:1176-1184).
		mobs.add(tengu);
		actors::Actor::add(tengu);
		tengu->notice();

		// Java: CellEmitter...burst(Speck.WOOL, 6);
		//       Sample.INSTANCE.play(Assets.Sounds.PUFF); -- VFX/SFX.

		state_ = State::FIGHT_START;

		// Java: Game.runOnRenderThread(() -> Music.INSTANCE.play(PRISON_BOSS,
		// true)). There is no render thread in the port, so it runs inline.
		Music::instance().play(Assets::Music::PRISON_BOSS, true);
		break;
	}

	case State::FIGHT_START: {
		if (tengu == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrisonBossLevel::progress(): tengu is null "
				"(PrisonBossLevel.java:475)");
		}

		clearEntities(&tenguCell);  // clear anything not in tengu's cell

		setMapPause();
		cleanMapState();

		// Linker anchor, not a call: see kLinkDoom.
		(void)kLinkDoom;
		const spd::Ref<actors::buffs::Buff> doom = tengu->buff(kDoom);
		actors::Actor::remove(tengu);
		mobs.remove(tengu);
		tengu->clearTime();
		// Java: TargetHealthIndicator.instance.target(null); -- unported UI.
		// Java: tengu.sprite.kill(); -- sprites are unported.
		if (doom != nullptr) {
			tengu->add(doom);
		}

		// Java: GameScene.flash(0x80FFFFFF); Sample.INSTANCE.play(BLAST); --
		// unported VFX/SFX.

		state_ = State::FIGHT_PAUSE;
		break;
	}

	case State::FIGHT_PAUSE: {
		if (tengu == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrisonBossLevel::progress(): tengu is null "
				"(PrisonBossLevel.java:498)");
		}

		// Java: Dungeon.hero.interrupt(); -- Hero-specific action reset. With
		// only a Char-level stand-in there is no Hero to interrupt.
		if (Dungeon::hero) {
			Dungeon::hero->interrupt();
		}

		clearEntities(&pauseSafeArea);

		setMapArena();
		cleanMapState();

		tengu->state = tengu->HUNTING;
		tengu->pos = (arena.left + arena.width() / 2) +
		             width() * (arena.top + 2);
		// Java: GameScene.add(tengu, 1) -- level-mobs bookkeeping plus the
		// scheduler entry, as in the START branch.
		mobs.add(tengu);
		actors::Actor::add(tengu);
		tengu->notice();

		// Java: CellEmitter...burst(Speck.WOOL, 6); GameScene.flash(...);
		//       Sample... -- VFX/SFX.

		state_ = State::FIGHT_ARENA;
		break;
	}

	case State::FIGHT_ARENA: {
		if (tengu == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrisonBossLevel::progress(): tengu is null "
				"(PrisonBossLevel.java:521)");
		}

		unseal();

		if (Dungeon::hero) {
			Dungeon::hero->interrupt();
		}
		actors::Char* const hero =
			&heroOrThrow("PrisonBossLevel::progress()");
		hero->pos = tenguCell.left + 4 + (tenguCell.top + 2) * width();
		// Java: Dungeon.hero.sprite.interruptMotion(); sprite.place(pos); and
		// Camera.main.snapTo(...) -- sprite/camera layer, unported.

		tengu->pos = pointToCell(tenguCellCenter);
		// Java: tengu.sprite.place(tengu.pos); -- sprite layer.

		// remove all mobs, but preserve allies
		spd::ArrayList<spd::Ref<actors::mobs::Mob>> allies;
		for (const spd::Ref<actors::mobs::Mob>& mob : mobs.toArray()) {
			if (mob->alignment == actors::Char::Alignment::ALLY &&
			    !mob->properties().contains(
			        actors::Char::Property::IMMOVABLE)) {
				allies.add(mob);
				mobs.remove(mob);
			}
		}

		setMapEnd();

		for (const spd::Ref<actors::mobs::Mob>& ally : allies) {
			do {
				ally->pos = randomTenguCellPos();
			} while (findMob(ally->pos) != nullptr ||
			         ally->pos == hero->pos);
			// Java: if (m.sprite != null) m.sprite.place(m.pos); -- sprites.
			mobs.add(ally);
		}

		tengu->die();

		clearEntities(&tenguCell);
		cleanMapState();

		for (const spd::Ref<items::Item>& item : storedItems) {
			if (!item->isInstanceOf(kBombItem) &&
			    !item->isInstanceOf(kShockerItem)) {
				// Java (:548-553): drop(item, randomTenguCellPos());
				drop(item, randomTenguCellPos());
			}
		}

		// Java: GameScene.flash(...); Sample... -- VFX/SFX.

		state_ = State::WON;

		// Java: Game.runOnRenderThread(... Music fadeOut(5f, -> end()) ...).
		// Armed inline instead of on a render thread.
		Music::instance().fadeOut(5.0f, spd::makeRef<EndMusicCallback>());
		break;
	}

	case State::WON:
	default:
		// Java's switch has no WON case: nothing happens.
		break;
	}
}

// ---------------------------------------------------------------------------
// Hero entry trigger (:576-595).
// ---------------------------------------------------------------------------

// Java: @Override public void occupyCell(Char ch) (:576-595)
// C++ SHADOW of Level::occupyCell (non-virtual).
void PrisonBossLevel::occupyCell(actors::Char& ch) {
	if (&ch == Dungeon::heroChar()) {
		switch (state_) {
		case State::START:
			if (cellToPoint(ch.pos).y > tenguCell.top) {
				progress();
			}
			break;
		case State::FIGHT_PAUSE:
			if (cellToPoint(ch.pos).y <= startHallway.top + 1) {
				progress();
			}
			break;
		default:
			break;
		}
	}

	Level::occupyCell(ch);
}

// ---------------------------------------------------------------------------
// Seal / unseal (Level.java :651-665, reproduced -- see the header note).
// ---------------------------------------------------------------------------

// Java: public void seal() -- Level.java:651-656.
void PrisonBossLevel::seal() {
	if (!locked) {
		locked = true;
		actors::Char* const hero = Dungeon::heroChar();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrisonBossLevel::seal(): Dungeon.hero is null "
				"(Level.seal: Buff.affect would NPE)");
		}
		// Linker anchor, not a call: see kLinkLockedFloor.
		(void)kLinkLockedFloor;
		actors::buffs::Buff::affect<actors::buffs::LockedFloor>(refOf(hero),
		                                                        kLockedFloor);
	}
}

// Java: public void unseal() -- Level.java:658-665.
void PrisonBossLevel::unseal() {
	if (locked) {
		locked = false;
		actors::Char* const hero = Dungeon::heroChar();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrisonBossLevel::unseal(): Dungeon.hero is null "
				"(Level.unseal: Dungeon.hero.buff would NPE)");
		}
		const spd::Ref<actors::buffs::Buff> lockedFloor = hero->buff(kLockedFloor);
		if (lockedFloor != nullptr) {
			lockedFloor->detach();
		}
	}
}

// ---------------------------------------------------------------------------
// Entity clearing and map-state reset (:326-380).
// ---------------------------------------------------------------------------

// Java: private void clearEntities(Rect safeArea) (:326-357). A null safeArea
// is Java's null.
void PrisonBossLevel::clearEntities(const Rect* safeArea) {
	for (const spd::Ref<items::Heap>& heap : heaps.valueList()) {
		if (heap == nullptr) {
			continue;
		}
		if (safeArea == nullptr ||
		    !safeArea->inside(cellToPoint(heap->pos))) {
			for (const spd::Ref<items::Item>& item : heap->items) {
				if (item == nullptr) {
					continue;
				}
				if (!item->isInstanceOf(kBomb) ||
				    static_cast<items::bombs::Bomb*>(item.get())->fuse ==
				        nullptr) {
					storedItems.add(item);
				}
			}
			// Java: heap.destroy(); -- also drops its sprite.
			heap->destroy();
		}
	}

	// Java: Dungeon.hero.buffs(HeavyBoomerang.CircleBack.class) -- an
	// unported buff. No such buff can exist in this build; a match refuses.
	actors::Char* const hero =
		&heroOrThrow("PrisonBossLevel::clearEntities()");
	if (!hero->buffs(kCircleBack).isEmpty()) {
		unportedMethod(
			"PrisonBossLevel::clearEntities()",
			"HeavyBoomerang$CircleBack::activeDepth/returnPos/cancel "
			"(PrisonBossLevel.java:338-343)");
	}

	levels::Level& level = levelOrThrow("PrisonBossLevel::clearEntities()");
	for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs.toArray()) {
		if (mob.get() != tengu.get() &&
		    (safeArea == nullptr ||
		     !safeArea->inside(cellToPoint(mob->pos)))) {
			mob->destroy();
			// Java: if (mob.sprite != null) mob.sprite.killAndErase(); --
			// sprites are unported.
		}
	}

	for (const spd::Ref<plants::Plant>& plant : plants.valueList()) {
		if (plant == nullptr) {
			continue;
		}
		if (safeArea == nullptr ||
		    !safeArea->inside(cellToPoint(plant->pos))) {
			plants.remove(plant->pos);
		}
	}

	// Linker anchor, not a call: see kLinkBomb.
	(void)kLinkBomb;
}

// Java: private void cleanMapState() (:359-380)
void PrisonBossLevel::cleanMapState() {
	buildFlagMaps();
	cleanWalls();

	spd::game::com::watabou::utils::BArray::setFalse(visited);
	spd::game::com::watabou::utils::BArray::setFalse(mapped);

	for (const spd::Ref<actors::blobs::Blob>& blob : blobs.values()) {
		blob->fullyClear();
	}
	// Java: addVisuals(); -- Level has no `visuals` Group in the port and
	// PrisonLevel::addPrisonVisuals() is unported (PrisonLevel.h).
	traps.clear();

	// Java (:372-376): removes every FadingTraps from customTiles, same
	// instanceof loop as cleanTenguCell().
	for (const spd::Ref<tiles::CustomTilemap>& vis : customTiles.toArray()) {
		if (vis != nullptr &&
		    std::strcmp(vis->javaClassName(), kFadingTraps) == 0) {
			static_cast<FadingTraps*>(vis.get())->remove();
		}
	}

	// Java: GameScene.resetMap(); -- the scene layer is unported.
	Dungeon::observe();
}

// ---------------------------------------------------------------------------
// Respawn (:731-748).
// ---------------------------------------------------------------------------

// Java: @Override public int randomRespawnCell(Char ch) (:731-748)
int PrisonBossLevel::randomRespawnCell(actors::Char* ch) {
	spd::ArrayList<int32_t> candidates;
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int cell = ENTRANCE_POS + i;
		if (flagAt(passable, cell, "PrisonBossLevel::randomRespawnCell") &&
		    actors::Actor::findChar(cell) == nullptr &&
		    (!actors::Char::hasProp(ch, actors::Char::Property::LARGE) ||
		     flagAt(openSpace, cell,
		            "PrisonBossLevel::randomRespawnCell"))) {
			candidates.add(cell);
		}
	}

	if (candidates.isEmpty()) {
		return -1;
	}
	return *Random::element(candidates.vec());
}

// ---------------------------------------------------------------------------
// Items preserved across a sealed resurrect (:628-641).
// ---------------------------------------------------------------------------

// Java: @Override public ArrayList<Item>
//     getItemsToPreserveFromSealedResurrect() (:628-641)
spd::ArrayList<spd::Ref<items::Item>>
PrisonBossLevel::getItemsToPreserveFromSealedResurrect() {
	// The Level base body (:667-688 of Level.java), reproduced because the
	// port's Level method is a loud stub.
	spd::ArrayList<spd::Ref<items::Item>> items;
	for (const spd::Ref<items::Heap>& heap : heaps.valueList()) {
		if (heap == nullptr) {
			continue;
		}
		if (heap->type == items::Heap::Type::HEAP) {
			for (const spd::Ref<items::Item>& item : heap->items) {
				if (item == nullptr) {
					continue;
				}
				if (item->isInstanceOf(kBomb)) {
					static_cast<items::bombs::Bomb*>(item.get())->fuse =
						nullptr;
				}
				items.add(item);
			}
		}
	}

	for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
		// Java: for (PinCushion b : m.buffs(PinCushion.class))
		//           items.addAll(b.getStuckItems());
		if (!mob->buffs(kPinCushion).isEmpty()) {
			unportedMethod(
				"PrisonBossLevel::getItemsToPreserveFromSealedResurrect()",
				"PinCushion::getStuckItems (Level.java:680-683)");
		}
	}

	actors::Char* const hero =
		&heroOrThrow(
			"PrisonBossLevel::getItemsToPreserveFromSealedResurrect()");
	if (!hero->buffs(kCircleBack).isEmpty()) {
		unportedMethod(
			"PrisonBossLevel::getItemsToPreserveFromSealedResurrect()",
			"HeavyBoomerang$CircleBack::activeDepth/cancel "
			"(Level.java:684-686)");
	}

	items.addAll(storedItems);

	// Java iterates a snapshot and removes BombItem/ShockerItem.
	const std::vector<spd::Ref<items::Item>> snapshot = items.toArray();
	for (const spd::Ref<items::Item>& item : snapshot) {
		if (item->isInstanceOf(kBombItem) ||
		    item->isInstanceOf(kShockerItem)) {
			items.remove(item);
		}
	}

	return items;
}

// ---------------------------------------------------------------------------
// Descriptive text (:750-776).
// ---------------------------------------------------------------------------

// Java: @Override public String tileName( int tile ) (:750-761)
spd::String PrisonBossLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(prisonLevelMessageClass(), "water_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:763-776)
spd::String PrisonBossLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::EMPTY_DECO:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "empty_deco_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// ---------------------------------------------------------------------------
// Nested CustomTilemap visuals (:779-988).
// ---------------------------------------------------------------------------

// Java's instance initializer (:781-783): texture = TERRAIN_FEATURES.
PrisonBossLevel::FadingTraps::FadingTraps() {
	// TODO(Assets): Assets.Environment.TERRAIN_FEATURES is not ported, so
	// `texture` keeps its null default and CustomTilemap::create() refuses
	// loudly if it is ever reached.
}

// Java: public void setCoveringArea(Rect area) (:791-798).
// NAME DEVIATION: the parameter is `a`, Java's `area` would shadow the field.
void PrisonBossLevel::FadingTraps::setCoveringArea(const Rect& a) {
	tileX = a.left;
	tileY = a.top;
	tileH = a.bottom - a.top;
	tileW = a.right - a.left;

	// Java: this.area = area; -- Rect::set avoids the deprecated implicit
	// copy assignment (-Wdeprecated-copy, the port's Point/Rect rule).
	area.set(a);
}

// Java's anonymous AlphaTweener inside setFade() (:862-869):
//   new AlphaTweener(vis, 0f, fadeDuration) {
//       protected void onComplete() {
//           super.onComplete(); vis.killAndErase(); killAndErase();
//       }
//   }
class PrisonBossLevel::FadingTraps::FadeTweener : public AlphaTweener {
public:
	explicit FadeTweener(const spd::Ref<Tilemap>& target, float alpha,
	                     float time)
	    : AlphaTweener(target.get(), alpha, time), vis_(target) {}
	~FadeTweener() override = default;

protected:
	void onComplete() override {
		// Java: super.onComplete();
		AlphaTweener::onComplete();
		// Java: vis.killAndErase();
		vis_->killAndErase();
		// Java: killAndErase(); -- erasing this tweener from its parent here
		// would drop the group's last Ref while update() is still on the
		// stack (the WardSprite/MobSprite precedent), so the dead member is
		// left for Group::recycle().
	}

private:
	spd::Ref<Tilemap> vis_;
};

// Java's anonymous Actor inside setFade() (:850-874):
//   new Actor() {
//       { actPriority = HERO_PRIO+1; }
//       protected boolean act() {
//           Actor.remove(this);
//           if (vis != null && vis.parent != null) {
//               Dungeon.level.customTiles.remove(FadingTraps.this);
//               vis.parent.add(new AlphaTweener(...));
//           }
//           return true;
//       }
//   }
// The owner Ref is Java's captured outer instance.
class PrisonBossLevel::FadingTraps::FadeActor
	: public actors::Actor,
	  public std::enable_shared_from_this<FadeActor> {
public:
	explicit FadeActor(const spd::Ref<FadingTraps>& owner) : owner_(owner) {
		// Java's instance initializer: actPriority = HERO_PRIO+1;
		actPriority_ = actors::Actor::HERO_PRIO + 1;
	}
	~FadeActor() override = default;

	// Java's anonymous class binary name (it is never saved as itself).
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "PrisonBossLevel$FadingTraps$1";
	}

	bool act() override {
		actors::Actor::remove(shared_from_this());

		if (owner_->vis != nullptr && owner_->vis->parent != nullptr) {
			levelOrThrow("PrisonBossLevel$FadingTraps$1::act")
				.customTiles.remove(owner_);
			owner_->vis->parent->add(spd::makeRef<FadeTweener>(
				owner_->vis, 0.0f, owner_->fadeDuration));
		}

		return true;
	}

private:
	spd::Ref<FadingTraps> owner_;
};

// Java: @Override public Tilemap create() (:800-824)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
PrisonBossLevel::FadingTraps::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<Tilemap> v = CustomTilemap::create();

	// Java: int[] data = new int[tileW*tileH];
	if (tileW < 0 || tileH < 0) {
		spd::throwJavaException(
			"NegativeArraySizeException",
			"PrisonBossLevel$FadingTraps::create: %d*%d", tileW, tileH);
	}
	std::vector<int> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);

	Level& level = levelOrThrow("PrisonBossLevel$FadingTraps::create");

	int cell;
	int i = 0;
	for (int y = tileY; y < tileY + tileH; y++) {
		cell = tileX + y * level.width();
		for (int x = tileX; x < tileX + tileW; x++) {
			const spd::Ref<traps::Trap> t = level.traps.get(cell);
			if (t != nullptr) {
				javaSet(data, static_cast<size_t>(i),
				        t->color + t->shape * 16,
				        "PrisonBossLevel$FadingTraps::create");
			} else {
				javaSet(data, static_cast<size_t>(i), -1,
				        "PrisonBossLevel$FadingTraps::create");
			}
			cell++;
			i++;
		}
	}

	if (v != nullptr) {
		v->map(data, tileW);
	}
	setFade();
	return v;
}

// Java: @Override public String name(int tileX, int tileY) (:826-833)
const char* PrisonBossLevel::FadingTraps::name(int x, int y) {
	Level& level = levelOrThrow("PrisonBossLevel$FadingTraps::name");
	const int cell = (tileX + x) + level.width() * (tileY + y);
	const spd::Ref<traps::Trap> trap = level.traps.get(cell);
	if (trap != nullptr) {
		nameText_ = messages::Messages::titleCase(trap->name());
		return nameText_.c_str();
	}
	return CustomTilemap::name(x, y);
}

// Java: @Override public String desc(int tileX, int tileY) (:835-842)
const char* PrisonBossLevel::FadingTraps::desc(int x, int y) {
	Level& level = levelOrThrow("PrisonBossLevel$FadingTraps::desc");
	const int cell = (tileX + x) + level.width() * (tileY + y);
	const spd::Ref<traps::Trap> trap = level.traps.get(cell);
	if (trap != nullptr) {
		descText_ = trap->desc();
		return descText_.c_str();
	}
	return CustomTilemap::desc(x, y);
}

// Java: private void setFade() (:844-875)
void PrisonBossLevel::FadingTraps::setFade() {
	if (vis == nullptr) {
		return;
	}

	vis->alpha(initialAlpha);

	// Java: Actor.addDelayed(new Actor(){...}, fadeDelay);
	actors::Actor::addDelayed(spd::makeRef<FadeActor>(selfRef()),
	                          fadeDelay);
}

// Java: private void remove() (:877-882)
void PrisonBossLevel::FadingTraps::remove() {
	if (vis != nullptr) {
		vis->killAndErase();
	}
	levelOrThrow("PrisonBossLevel$FadingTraps::remove")
		.customTiles.remove(selfRef());
}

// The Ref Java passed as `this` (:861, :881). An unmanaged instance has none;
// refuse loudly rather than fabricate a dangling one (the Buff::selfRef rule).
spd::Ref<PrisonBossLevel::FadingTraps>
PrisonBossLevel::FadingTraps::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"FadingTraps::selfRef() on an unmanaged FadingTraps (%s): "
			"construct it with spd::makeRef or the class registry",
			javaClassName());
	}
	return shared_from_this();
}

const char* PrisonBossLevel::FadingTraps::javaClassName() const {
	return kFadingTraps;
}

// ---------------------------------------------------------------------------
// ExitVisual (:886-930)
// ---------------------------------------------------------------------------

// Java's instance initializer (:888-893):
//   texture = Assets.Environment.PRISON_EXIT; tileW = 14; tileH = 11;
PrisonBossLevel::ExitVisual::ExitVisual() {
	// TODO(Assets): Assets.Environment.PRISON_EXIT is not ported, so `texture`
	// keeps its null default and CustomTilemap::create() refuses loudly.
	tileW = 14;
	tileH = 11;
}

// Java: @Override public Tilemap create() (:911-920)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
PrisonBossLevel::ExitVisual::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<Tilemap> v = CustomTilemap::create();

	// Java: int[] data = mapSimpleImage(0, 0, TEX_WIDTH);
	std::vector<int> data = mapSimpleImage(0, 0, TEX_WIDTH);
	for (size_t i = 0; i < data.size(); i++) {
		// Java: if (render[i] == 0) data[i] = -1;
		if (byteAt(kExitVisualRender, sizeof(kExitVisualRender), i,
		           "PrisonBossLevel$ExitVisual::create") == 0) {
			javaSet(data, i, -1, "PrisonBossLevel$ExitVisual::create");
		}
	}
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:922-929)
void PrisonBossLevel::ExitVisual::restoreFromBundle(spd::Bundle& bundle) {
	CustomTilemap::restoreFromBundle(bundle);
	tileX = 11;
	tileY = 10;
	tileW = 14;
	tileH = 11;
}

const char* PrisonBossLevel::ExitVisual::javaClassName() const {
	return kExitVisual;
}

// ---------------------------------------------------------------------------
// ExitVisualWalls (:932-988)
// ---------------------------------------------------------------------------

// Java's instance initializer (:934-939):
//   texture = Assets.Environment.PRISON_EXIT; tileW = 14; tileH = 22;
PrisonBossLevel::ExitVisualWalls::ExitVisualWalls() {
	// TODO(Assets): Assets.Environment.PRISON_EXIT is not ported (see
	// ExitVisual).
	tileW = 14;
	tileH = 22;
}

// Java: @Override public Tilemap create() (:968-977)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
PrisonBossLevel::ExitVisualWalls::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<Tilemap> v = CustomTilemap::create();

	// Java: int[] data = mapSimpleImage(0, 10, TEX_WIDTH);
	std::vector<int> data = mapSimpleImage(0, 10, TEX_WIDTH);
	for (size_t i = 0; i < data.size(); i++) {
		// Java: if (render[i] == 0) data[i] = -1;
		if (byteAt(kExitVisualWallsRender, sizeof(kExitVisualWallsRender), i,
		           "PrisonBossLevel$ExitVisualWalls::create") == 0) {
			javaSet(data, i, -1,
			        "PrisonBossLevel$ExitVisualWalls::create");
		}
	}
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:979-986)
void PrisonBossLevel::ExitVisualWalls::restoreFromBundle(
	spd::Bundle& bundle) {
	CustomTilemap::restoreFromBundle(bundle);
	tileX = 11;
	tileY = 10;
	tileW = 14;
	tileH = 22;
}

const char* PrisonBossLevel::ExitVisualWalls::javaClassName() const {
	return kExitVisualWalls;
}

// addVisuals() (:401-406) is not ported: Level has no `visuals` Group in the
// port and PrisonLevel::addPrisonVisuals() is unported (PrisonLevel.h).

// Registered by hand, so the generated registry drops its stub once the
// generator runs. The literal must be spelled here: tools/gen_class_registry.py
// recognises registrations by their string literal.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel",
	PrisonBossLevel);

const bool kRegisteredFadingTraps = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$"
	"FadingTraps",
	PrisonBossLevel::FadingTraps);

const bool kRegisteredExitVisual = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$"
	"ExitVisual",
	PrisonBossLevel::ExitVisual);

const bool kRegisteredExitVisualWalls = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$"
	"ExitVisualWalls",
	PrisonBossLevel::ExitVisualWalls);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
