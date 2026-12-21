// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.Level
// (SPN v4.0.3). See Level.h for what is ported, what is stubbed, and the
// representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WellWater.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Awareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/RevealedArea.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Challenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpiritHawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineSense.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/PhantomPiranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/DimensionalSundial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/EyeOfNewt.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/HeavyBoomerang.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/HighGrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using items::Generator;

// ---------------------------------------------------------------------------
// Save keys -- Level.java:201-217, verbatim (they are the save format).
// ---------------------------------------------------------------------------

namespace {

const char* const VERSION = "version";
const char* const WIDTH = "width";
const char* const HEIGHT = "height";
const char* const MAP = "map";
const char* const VISITED = "visited";
const char* const MAPPED = "mapped";
const char* const TRANSITIONS = "transitions";
const char* const LOCKED = "locked";
const char* const HEAPS = "heaps";
const char* const PLANTS = "plants";
const char* const TRAPS = "traps";
const char* const CUSTOM_TILES = "customTiles";
const char* const CUSTOM_TERRAIN = "customTerrain";
const char* const CUSTOM_WALLS = "customWalls";
const char* const MOBS = "mobs";
const char* const BLOBS = "blobs";
const char* const FEELING = "feeling";
// Literal keys used inline by restore/store (:459, :465, :470, :504-506).
const char* const MOBS_TO_SPAWN = "mobs_to_spawn";
const char* const RESPAWNER = "respawner";
const char* const TARGETED_CELLS = "targeted_cells";

// findPrizeItem() asks `item instanceof TrinketCatalyst` (:844). The class has
// no public Java-name constant (its name lives in TrinketCatalyst.cpp), so the
// binary name is spelled here, as the other cross-TU name checks do.
const char* const TRINKET_CATALYST =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";

// Concrete Level subclass names that updateCellFlags() tests with
// `instanceof`. No subclass is ported, so no instance can ever match; the
// exact-name comparison is documented in the header's NOT PORTED list.
const char* const SEWER_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel";

// updateFieldOfView()'s instanceof checks (:1337-1338, :1352, :1417). Each
// named class is unported, so no instance can exist; an exact-name match would
// mean a test double or a future port, and the branch is a loud refusal.
const char* const MINING_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";
const char* const YOG_FIST_SOILED =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$SoiledFist";
const char* const GNOLL_GEOMANCER =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer";
const char* const SPIRIT_HAWK_ALLY =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.SpiritHawk$HawkAlly";
const char* const SMOKE_SCREEN =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";

// The buffs updateFieldOfView() queries by class (:1326, :1385-1390,
// :1479-1516).
const char* const BLINDNESS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const SHADOWS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows";
const char* const MIND_VISION =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
const char* const MAGICAL_SIGHT =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight";
const char* const AWARENESS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";
const char* const REVEALED_AREA =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea";
const char* const DIVINE_SENSE_TRACKER =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineSense$DivineSenseTracker";
const char* const TALISMAN_CHAR_AWARENESS =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness";
const char* const TALISMAN_HEAP_AWARENESS =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$HeapAwareness";
const char* const POWER_BUFF =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";

// Java: private static boolean[] modifiableBlocking; (:1319). Scratch copy of
// losBlocking for sight sources that see through grass or shrouding fog. It
// persists between calls exactly like the Java field, and every use starts by
// copying the whole of losBlocking into it, so no stale entry survives.
BoolArray modifiableBlocking;

// occupyCell()/pressCell() name queries and instanceof checks (:1169-1315).
const char* const BURNING =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const OOZE =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
// occupyCell()'s RejuvenatingSteps branch (:1196-1207): the two nested
// Talent buffs.
const char* const REJUVENATING_STEPS_COOLDOWN =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"RejuvenatingStepsCooldown";
const char* const REJUVENATING_STEPS_FURROW =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"RejuvenatingStepsFurrow";
const char* const TIME_FREEZE =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";
const char* const TIME_BUBBLE =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
// plant()'s `ch instanceof WandOfRegrowth.Lotus` (:1084), the port's
// -fno-rtti class identity check.
const char* const LOTUS =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Lotus";
// beforeTransition()'s per-floor buffs (:624-632).
const char* const WARRIOR_FOOD_IMMUNITY =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WarriorFoodImmunity";
const char* const CHALLENGE_ARENA =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
const char* const DUEL_PARTICIPANT =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$DuelParticipant";
const char* const STASIS_BUFF =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Stasis$StasisBuff";
// seal()/unseal()'s LockedFloor (:654, :661).
const char* const LOCKED_FLOOR =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
// getItemsToPreserveFromSealedResurrect()'s class queries (:677-686).
const char* const BOMB =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const PIN_CUSHION =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const CIRCLE_BACK =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang$CircleBack";

// Java: Messages.get(Stasis.StasisBuff.class, "left_behind") (:638).
const messages::MessageClass kStasisBuffMessages{STASIS_BUFF, nullptr};
// -fno-rtti: exact names stand in for instanceof (no subclass can exist yet).
const char* const HERO_CLASS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const SHEEP =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";
const char* const PIRANHA =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const PHANTOM_PIRANHA =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";
const char* const WEB =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";
const char* const SACRIFICIAL_FIRE =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire";
// Java: SacrificialFire.Marked.class -- the nested name's $ form.
const char* const SACRIFICIAL_FIRE_MARKED =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked";

// Exact dotted-name test, the -fno-rtti stand-in for instanceof.
bool isNamed(const actors::Char* ch, const char* javaName) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), javaName) == 0;
}

// The established Ref-of-Char idiom (HighGrass.cpp): Buff::affect/count take
// a Ref<Char>, and an object with no shared owner cannot supply one.
spd::Ref<actors::Char> charRef(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java indexes the FOV arrays unchecked in updateFieldOfView; a malformed
// position is an ArrayIndexOutOfBoundsException there. These keep the C++ free
// of out-of-bounds reads while preserving that outcome.
bool checkedFovGet(const BoolArray& fov, int idx, const char* where) {
	if (idx < 0 || static_cast<size_t>(idx) >= fov.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d, length %d", where,
			idx, static_cast<int>(fov.size()));
	}
	return fov[static_cast<size_t>(idx)] != 0;
}

void checkedFovSet(BoolArray& fov, int idx, const char* where) {
	if (idx < 0 || static_cast<size_t>(idx) >= fov.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d, length %d", where,
			idx, static_cast<int>(fov.size()));
	}
	fov[static_cast<size_t>(idx)] = 1;
}

// Java: private static boolean[] heroMindFov; (:1317). Persists between calls
// exactly like the Java static; every use resets or reallocates it first.
BoolArray heroMindFov;

// `mob instanceof Mimic` -- Mimic plus every concrete subclass in the pinned
// Java tree. A new subclass must be added here (SacrificialFire.cpp documents
// the same -fno-rtti hazard).
bool isMimicName(const char* name) {
	return std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic") ==
	           0 ||
	       std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	           "GoldenMimic") == 0 ||
	       std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	           "CrystalMimic") == 0 ||
	       std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	           "EbonyMimic") == 0;
}

// `m instanceof WandOfWarding.Ward` -- Ward and its WardSentry subclass. Both
// nested classes are declared but not defined in the port (WandOfWarding.h),
// so no instance can exist today; the name list is the complete Java answer.
bool isWardName(const char* name) {
	return std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.items.wands."
	           "WandOfWarding$Ward") == 0 ||
	       std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.items.wands."
	           "WandOfWarding$WardSentry") == 0;
}

// `m instanceof WandOfRegrowth.Lotus` (declared, not defined -- see above).
bool isLotusName(const char* name) {
	return std::strcmp(
	           name,
	           "com.shatteredpixel.shatteredpixeldungeon.items.wands."
	           "WandOfRegrowth$Lotus") == 0;
}

// Static-archive linkage: occupyCell()/pressCell() name these mobs only by
// dotted string (Piranha also through a cast), so a static library would drop
// their translation units and SPD_REGISTER_CLASS initialisers. These
// never-invoked thunks supply the missing references; the volatile reads in
// occupyCell() stop the optimiser discarding them (MobSpawner.cpp pattern).
spd::Ref<actors::mobs::Piranha> (*volatile const kLinkPiranha)() = []() {
	return spd::makeRef<actors::mobs::Piranha>();
};
spd::Ref<actors::mobs::PhantomPiranha> (*volatile const kLinkPhantomPiranha)() =
	[]() { return spd::makeRef<actors::mobs::PhantomPiranha>(); };
spd::Ref<actors::mobs::npcs::Sheep> (*volatile const kLinkSheep)() = []() {
	return spd::makeRef<actors::mobs::npcs::Sheep>();
};
// occupyCell() reaches SacrificialFire only by dotted name and through
// Buff::prolong's template, so the same anchor is needed for it and Marked.
spd::Ref<actors::blobs::SacrificialFire> (*volatile const kLinkSacrificialFire)() =
	[]() { return spd::makeRef<actors::blobs::SacrificialFire>(); };
spd::Ref<actors::blobs::SacrificialFire::Marked> (
	*volatile const kLinkSacrificialFireMarked)() =
	[]() { return spd::makeRef<actors::blobs::SacrificialFire::Marked>(); };

// ---------------------------------------------------------------------------
// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would load or act on missing
// objects, which is the undiagnosable failure mode.
// ---------------------------------------------------------------------------
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported",
		method, dependency);
}

// Java's `new X()` for a prelude item: the registry factory runs the real
// constructor (and its RNG draws) when X is ported, and aborts at the call
// site when it is not -- never before the Java would have drawn, never by
// silently skipping the item.
spd::Ref<items::Item> newItemForPrelude(const char* javaName) {
	spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"%s is not ported; the Java constructor cannot be reproduced",
			javaName);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr ||
	    std::strcmp(raw->javaClassName(), javaName) != 0) {
		spd::throwJavaException(
			"ClassCastException", "Level::create: registry entry %s built %s",
			javaName, raw == nullptr ? "null" : raw->javaClassName());
	}
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

// SEAM: Char.hasProp(ch, Char.Property.LARGE). See Level.h. Now that Char is
// ported the real predicate is installed here (the same-TU definition avoids
// any static-initialisation-order question).
bool realCharLargeCheck(const actors::Char* ch) {
	return actors::Char::hasProp(ch, actors::Char::Property::LARGE);
}
Level::CharLargeCheck g_charLargeCheck = &realCharLargeCheck;

// SEAM: `scene instanceof GameScene`. Nothing installs the real one yet; no
// scene means Java's GameScene.add/pressCell guards are false.
bool noGameScene() {
	return false;
}
Level::GameSceneCheck g_gameSceneCheck = &noGameScene;

// `item instanceof Dewdrop` (Challenges.isItemBlocked's argument).
const char* const DEWDROP =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t wrapSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}
// Java's int division/remainder: /0 throws ArithmeticException, and
// INT_MIN/-1 overflows (wraps to INT_MIN for division, 0 for remainder).
int32_t javaDiv(int32_t a, int32_t b) {
	if (b == 0) {
		spd::throwJavaException("ArithmeticException", "Level: int division by zero");
	}
	if (b == -1) return static_cast<int32_t>(0u - static_cast<uint32_t>(a));
	return a / b;
}
int32_t javaRem(int32_t a, int32_t b) {
	if (b == 0) {
		spd::throwJavaException("ArithmeticException", "Level: int remainder by zero");
	}
	if (b == -1) return 0;
	return a % b;
}

// Terrain.flags[terrain] with Java's array bounds check made explicit (an
// invalid terrain id in a corrupt save is an ArrayIndexOutOfBoundsException
// there, not silent memory).
int32_t terrainFlags(int32_t terrain) {
	if (terrain < 0 || terrain >= 256) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level: terrain id %d is outside Terrain.flags[256]",
		                        terrain);
	}
	return Terrain::flags[static_cast<size_t>(terrain)];
}

// Checked boolean-array read for the openSpace computation, where Java indexes
// neighbouring cells unchecked and would throw on a malformed map. Returning
// the abort keeps the C++ free of out-of-bounds reads while preserving the
// observable outcome (both die).
bool flagAt(const BoolArray& a, int idx) {
	if (idx < 0 || static_cast<size_t>(idx) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level: cell %d is outside a %d-cell array", idx,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(idx)] != 0;
}

// Bundle::putBooleanArray takes Java's bool[], the port's BoolArray is
// uint8_t-based (BArray.h documents why). Copy into a real bool buffer.
void putBooleanArray(spd::Bundle& bundle, const char* key, const BoolArray& a) {
	std::unique_ptr<bool[]> tmp(new bool[a.size()]);
	for (size_t i = 0; i < a.size(); i++) tmp[i] = a[i] != 0;
	bundle.putBooleanArray(key, tmp.get(), a.size());
}

BoolArray toBoolArray(const std::vector<bool>& v) {
	BoolArray out;
	out.reserve(v.size());
	for (bool b : v) out.push_back(b ? 1 : 0);
	return out;
}

std::vector<int> toJavaIntArray(const std::vector<int32_t>& v) {
	return std::vector<int>(v.begin(), v.end());
}

std::vector<int32_t> fromJavaIntArray(const std::vector<int>& v) {
	return std::vector<int32_t>(v.begin(), v.end());
}

// Lowercase for a message key; Java uses toLowerCase(Locale.ENGLISH) and the
// names are ASCII.
std::string asciiLower(const char* s) {
	std::string out(s);
	for (char& c : out) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return out;
}

// Messages.get(Level.class, key) and Messages.get(Feeling.class, key), which
// the current Messages API cannot express: it takes Bundlable objects, and
// Level is abstract while Feeling is an enum (not Bundlable). The key
// transform is Messages.java:127-135 -- strip the game's package prefix,
// append "." + key, lowercase -- so it is reproduced here for these two
// classes only. (Gap noted for the Messages owner: a get(Class, key) overload
// would delete this helper.)
std::string levelMessageKey(const char* key) {
	return std::string("levels.level.") + key;
}

spd::String levelMessage(const char* key) {
	return messages::Messages::get(levelMessageKey(key).c_str());
}

// Linker anchor for the Blob classes Level restores by registry NAME: a
// restore-only binary has no direct Web symbol, and --gc-sections could drop
// occupyCell() together with its Web::affectChar reference. Constructing a Web
// also references Blob::Blob, so this one anchor keeps Web.cpp, Blob.cpp and
// both SPD_REGISTER_CLASS initializers in the link. Never called: the volatile
// read in restoreFromBundle() is what matters (GrippingTrap.cpp kLinkCripple).
spd::Ref<actors::blobs::Web> (*volatile const kLinkWeb)() = []() {
	return spd::makeRef<actors::blobs::Web>();
};

}  // namespace

// ---------------------------------------------------------------------------
// Feeling (:127-144)
// ---------------------------------------------------------------------------

const std::array<const char*, 8> Level::FEELING_NAMES = {
	"NONE", "CHASM", "WATER", "GRASS", "DARK", "LARGE", "TRAPS", "SECRETS"};

// Java: public String title() { return Messages.get(this, name()+"_title"); }
spd::String Level::feelingTitle(Feeling feeling) {
	const std::string full =
		"levels.level$feeling." +
		asciiLower(FEELING_NAMES[static_cast<size_t>(feeling)]) + "_title";
	return messages::Messages::get(full.c_str());
}

// Java: public String desc() { return Messages.get(this, name()+"_desc"); }
spd::String Level::feelingDesc(Feeling feeling) {
	const std::string full =
		"levels.level$feeling." +
		asciiLower(FEELING_NAMES[static_cast<size_t>(feeling)]) + "_desc";
	return messages::Messages::get(full.c_str());
}

// ---------------------------------------------------------------------------
// Seam installation
// ---------------------------------------------------------------------------

void Level::setCharLargeCheck(CharLargeCheck check) {
	g_charLargeCheck = check ? check : &realCharLargeCheck;
}

void Level::setGameSceneCheck(GameSceneCheck check) {
	g_gameSceneCheck = check ? check : &noGameScene;
}

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

// Java field initialiser: viewDistance = Dungeon.isChallenged(DARKNESS) ? 2:8
// (:159), evaluated when a Level is constructed.
Level::Level() {
	viewDistance = Dungeon::isChallenged(Challenges::DARKNESS) ? 2 : 8;
}

// ---------------------------------------------------------------------------
// create() (:219-326) -- the item/feeling prelude is ported; it aborts on the
// first unported item (see Level.h). The build loop, flag maps and subclass
// hooks are faithful.
// ---------------------------------------------------------------------------

void Level::create() {
	// Java: TargetedCell.cells.clear(); (:221)
	effects::TargetedCell::cells.clear();

	Random::pushGenerator(Dungeon::seedCurDepth());

	// Java (:225-301): the item/feeling prelude. Every constructor is the
	// real one (through the registry), so its RNG draws match Java exactly;
	// an unported item aborts at its `new` call, before any draw it would
	// have made.
	if (!Dungeon::bossLevel() && Dungeon::branch == 0) {
		addItemToSpawn(Generator::random(Generator::Category::FOOD));

		if (Dungeon::posNeeded()) {
			Dungeon::LimitedDrops::STRENGTH_POTIONS.count++;
			addItemToSpawn(newItemForPrelude(
				"com.shatteredpixel.shatteredpixeldungeon.items.potions."
				"PotionOfStrength"));
		}
		if (Dungeon::souNeeded()) {
			Dungeon::LimitedDrops::UPGRADE_SCROLLS.count++;
			// every 2nd scroll of upgrade is removed with forbidden runes
			if (!Dungeon::isChallenged(Challenges::NO_SCROLLS) ||
			    Dungeon::LimitedDrops::UPGRADE_SCROLLS.count % 2 != 0) {
				addItemToSpawn(newItemForPrelude(
					"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
					"ScrollOfUpgrade"));
			}
		}
		if (Dungeon::asNeeded()) {
			Dungeon::LimitedDrops::ARCANE_STYLI.count++;
			addItemToSpawn(newItemForPrelude(
				"com.shatteredpixel.shatteredpixeldungeon.items.Stylus"));
		}
		if (Dungeon::enchStoneNeeded()) {
			Dungeon::LimitedDrops::ENCH_STONE.drop();
			addItemToSpawn(newItemForPrelude(
				"com.shatteredpixel.shatteredpixeldungeon.items.stones."
				"StoneOfEnchantment"));
		}
		if (Dungeon::intStoneNeeded()) {
			Dungeon::LimitedDrops::INT_STONE.drop();
			addItemToSpawn(newItemForPrelude(
				"com.shatteredpixel.shatteredpixeldungeon.items.stones."
				"StoneOfIntuition"));
		}
		if (Dungeon::trinketCataNeeded()) {
			Dungeon::LimitedDrops::TRINKET_CATA.drop();
			addItemToSpawn(newItemForPrelude(
				"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
				"TrinketCatalyst"));
		}

		if (Dungeon::depth > 1) {
			// 50% chance of getting a level feeling, ~7.15% for each feeling
			switch (Random::Int(14)) {
			case 0:
				feeling = Feeling::CHASM;
				break;
			case 1:
				feeling = Feeling::WATER;
				break;
			case 2:
				feeling = Feeling::GRASS;
				break;
			case 3:
				feeling = Feeling::DARK;
				// Java: Math.round(5*viewDistance/8f)
				viewDistance = spd::Math::round(
					static_cast<float>(5 * viewDistance) / 8.0f);
				break;
			case 4:
				feeling = Feeling::LARGE;
				addItemToSpawn(Generator::random(Generator::Category::FOOD));
				break;
			case 5:
				feeling = Feeling::TRAPS;
				break;
			case 6:
				feeling = Feeling::SECRETS;
				break;
			default: {
				// Pre-generate the floats so Random is called consistently
				// (Java comment). The trinket chances are unported, so the
				// decision aborts AFTER the two draws -- never before.
				const float mossyChance = Random::Float();
				const float trapMechChance = Random::Float();
				(void)mossyChance;
				(void)trapMechChance;
				unportedMethod(
					"Level::create (level feeling)",
					"MossyClump.overrideNormalLevelChance/getNextFeeling and "
					"TrapMechanism.overrideNormalLevelChance/getNextFeeling");
			}
			}
		}
	}

	do {
		width_ = height_ = length_ = 0;

		transitions = spd::ArrayList<spd::Ref<features::LevelTransition>>();

		mobs = spd::HashSet<spd::Ref<actors::mobs::Mob>>();
		heaps = spd::game::com::watabou::utils::SparseArray<
			spd::Ref<items::Heap>>();
		blobs = spd::HashMap<const spd::Class*,
		                    spd::Ref<actors::blobs::Blob>>();
		plants = spd::game::com::watabou::utils::SparseArray<
			spd::Ref<plants::Plant>>();
		traps = spd::game::com::watabou::utils::SparseArray<
			spd::Ref<traps::Trap>>();
		customTiles = spd::ArrayList<spd::Ref<tiles::CustomTilemap>>();
		customTerrain = spd::ArrayList<spd::Ref<tiles::CustomTilemap>>();
		customWalls = spd::ArrayList<spd::Ref<tiles::CustomTilemap>>();
	} while (!build());

	buildFlagMaps();
	cleanWalls();

	createMobs();
	createItems();

	Random::popGenerator();
}

// Java: public void setSize(int w, int h) (:328-354)
void Level::setSize(int w, int h) {
	width_ = w;
	height_ = h;
	length_ = wrapMul(w, h);
	if (length_ < 0) {
		// Java: new int[negative] throws NegativeArraySizeException.
		spd::throwJavaException("NegativeArraySizeException",
		                        "Level::setSize(%d, %d) yields length %d", w, h,
		                        length_);
	}
	const size_t n = static_cast<size_t>(length_);

	map.assign(n, feeling == Feeling::CHASM ? Terrain::CHASM : Terrain::WALL);

	visited.assign(n, 0);
	mapped.assign(n, 0);

	heroFOV.assign(n, 0);

	passable.assign(n, 0);
	losBlocking.assign(n, 0);
	flamable.assign(n, 0);
	secret.assign(n, 0);
	solid.assign(n, 0);
	avoid.assign(n, 0);
	water.assign(n, 0);
	pit.assign(n, 0);

	openSpace.assign(n, 0);

	PathFinder::setMapSize(w, h);
}

// Java: public void reset() (:356-364)
void Level::reset() {
	// Java iterates a snapshot (mobs.toArray) while removing. Ref elements are
	// cheap to copy, so the snapshot is the vector copy.
	const std::vector<spd::Ref<actors::mobs::Mob>> snapshot = mobs.vec();
	for (const spd::Ref<actors::mobs::Mob>& mob : snapshot) {
		// Java: if (!mob.reset()) mobs.remove(mob);
		if (!mob->reset()) {
			mobs.remove(mob);
		}
	}
	createMobs();
}

// Java: public void playLevelMusic() -- do nothing by default (:366-368)
void Level::playLevelMusic() {}

// ---------------------------------------------------------------------------
// Save format (:370-507)
// ---------------------------------------------------------------------------

// Java: @Override public void restoreFromBundle(Bundle) (:370-483)
void Level::restoreFromBundle(spd::Bundle& bundle) {
	version = bundle.getInt(VERSION);

	// saves from before v3.1.1 are not supported
	if (version < V3_1_1) {
		// Java: throw new RuntimeException("old save");
		spd::throwJavaException("RuntimeException", "old save");
	}

	setSize(bundle.getInt(WIDTH), bundle.getInt(HEIGHT));

	mobs = spd::HashSet<spd::Ref<actors::mobs::Mob>>();
	heaps = spd::game::com::watabou::utils::SparseArray<spd::Ref<items::Heap>>();
	blobs = spd::HashMap<const spd::Class*, spd::Ref<actors::blobs::Blob>>();
	plants = spd::game::com::watabou::utils::SparseArray<spd::Ref<plants::Plant>>();
	traps = spd::game::com::watabou::utils::SparseArray<spd::Ref<traps::Trap>>();
	customTiles = spd::ArrayList<spd::Ref<tiles::CustomTilemap>>();
	customTerrain = spd::ArrayList<spd::Ref<tiles::CustomTilemap>>();
	customWalls = spd::ArrayList<spd::Ref<tiles::CustomTilemap>>();

	map = fromJavaIntArray(bundle.getIntArray(MAP));

	visited = toBoolArray(bundle.getBooleanArray(VISITED));
	mapped = toBoolArray(bundle.getBooleanArray(MAPPED));

	transitions = spd::ArrayList<spd::Ref<features::LevelTransition>>();
	for (spd::Bundlable* b : bundle.getCollection(TRANSITIONS)) {
		if (b == nullptr) continue;
		// Java's blind cast `(LevelTransition) b` throws ClassCastException on
		// a mismatch; with no RTTI the class name is the check.
		if (std::strcmp(b->javaClassName(),
		                features::LevelTransition::JAVA_CLASS_NAME) != 0) {
			spd::throwJavaException(
				"ClassCastException",
				"Level::restoreFromBundle: transitions contains %s",
				b->javaClassName());
		}
		// Adopt the registry-created object (Bundle hands over ownership),
		// exactly like Char::restoreFromBundle does for buffs.
		transitions.add(spd::Ref<features::LevelTransition>(
			static_cast<features::LevelTransition*>(b)));
	}

	locked = bundle.getBoolean(LOCKED);

	// Java (:403-420): the container elements. getCollection() builds each
	// entry through the class registry, so the downcast below is Java's own
	// blind cast `(Heap) h` -- the registry only builds the classes the Java
	// save tree declared (the same -fno-rtti contract as the blob loop).
	for (spd::Bundlable* h : bundle.getCollection(HEAPS)) {
		if (h == nullptr) continue;
		const spd::Ref<items::Heap> heap(static_cast<items::Heap*>(h));
		// Java: if (!heap.isEmpty()) heaps.put(heap.pos, heap);
		if (!heap->isEmpty()) {
			heaps.put(heap->pos, heap);
		}
	}

	for (spd::Bundlable* p : bundle.getCollection(PLANTS)) {
		if (p == nullptr) continue;
		const spd::Ref<plants::Plant> plant(static_cast<plants::Plant*>(p));
		plants.put(plant->pos, plant);
	}

	for (spd::Bundlable* p : bundle.getCollection(TRAPS)) {
		if (p == nullptr) continue;
		const spd::Ref<traps::Trap> trap(static_cast<traps::Trap*>(p));
		traps.put(trap->pos, trap);
	}

	// Java (:420-439): the custom tilemap lists. CustomTilemap is ported and
	// its concrete subclasses are registered, so these restore for real.
	// Java's blind cast `(CustomTilemap) p`: the registry only builds classes
	// the Java save tree declared, so the cast is as safe as Java's (the blob
	// loop below documents the same -fno-rtti contract).
	for (spd::Bundlable* p : bundle.getCollection(CUSTOM_TILES)) {
		if (p == nullptr) continue;
		customTiles.add(spd::Ref<tiles::CustomTilemap>(
			static_cast<tiles::CustomTilemap*>(p)));
	}

	for (spd::Bundlable* p : bundle.getCollection(CUSTOM_TERRAIN)) {
		if (p == nullptr) continue;
		customTerrain.add(spd::Ref<tiles::CustomTilemap>(
			static_cast<tiles::CustomTilemap*>(p)));
	}

	for (spd::Bundlable* p : bundle.getCollection(CUSTOM_WALLS)) {
		if (p == nullptr) continue;
		customWalls.add(spd::Ref<tiles::CustomTilemap>(
			static_cast<tiles::CustomTilemap*>(p)));
	}

	// Java (:440-446): Mob mob = (Mob)m; if (mob != null) mobs.add(mob);
	for (spd::Bundlable* m : bundle.getCollection(MOBS)) {
		if (m == nullptr) continue;
		mobs.add(spd::Ref<actors::mobs::Mob>(
			static_cast<actors::mobs::Mob*>(m)));
	}

	// The Web class is restored by registry name; keep its TU (and Blob's)
	// linked even if occupyCell() is garbage-collected. See kLinkWeb.
	(void)kLinkWeb;
	for (spd::Bundlable* b : bundle.getCollection(BLOBS)) {
		if (b == nullptr) continue;
		// Java's blind cast `(Blob) b`: the registry only builds the classes
		// the Java save tree declared, so the cast is as safe as Java's
		// (Char::restoreFromBundle documents the same contract).
		const spd::Ref<actors::blobs::Blob> blob(
			static_cast<actors::blobs::Blob*>(b));
		// Java: blobs.put( blob.getClass(), blob ). -fno-rtti has no
		// getClass(); the registered Class for the object's Java name is the
		// port's class identity.
		const spd::Class* const type = spd::findClass(blob->javaClassName());
		if (type == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"Level::restoreFromBundle(blobs): %s is not registered",
				blob->javaClassName());
		}
		blobs.put(type, blob);
	}

	feeling = static_cast<Feeling>(bundle.getEnum(
		FEELING, FEELING_NAMES.data(), static_cast<int>(FEELING_NAMES.size())));
	if (feeling == Feeling::DARK) {
		// Java: Math.round(5 * viewDistance / 8f) -- int multiply, float divide.
		viewDistance =
			spd::Math::round(static_cast<float>(5 * viewDistance) / 8.0f);
	}

	if (bundle.contains(MOBS_TO_SPAWN)) {
		for (spd::Class* mob : bundle.getClassArray(MOBS_TO_SPAWN)) {
			if (mob != nullptr) mobsToSpawn.add(mob);
		}
	}

	// Java (:465-467): if (bundle.contains("respawner")) respawner =
	// (MobSpawner) bundle.get("respawner");
	if (bundle.contains(RESPAWNER)) {
		spd::Bundlable* r = bundle.get(RESPAWNER);
		respawner = r == nullptr ? nullptr
		                         : spd::Ref<actors::mobs::MobSpawner>(
		                               static_cast<actors::mobs::MobSpawner*>(r));
	}

	// Java (:469-478): TargetedCell.cells.clear(); then re-index every saved
	// cell by its pos. The port's table is a non-owning index, so this Level
	// keeps the restored Refs until GameScene::create() adopts them.
	effects::TargetedCell::cells.clear();
	targetedCells.clear();
	if (bundle.contains(TARGETED_CELLS)) {
		for (spd::Bundlable* c : bundle.getCollection(TARGETED_CELLS)) {
			// Java's blind cast `(TargetedCell) c`: the registry only builds
			// the classes the Java save tree declared, as safe as Char's.
			effects::TargetedCell* const cell =
				static_cast<effects::TargetedCell*>(c);
			if (cell != nullptr) {
				targetedCells.push_back(spd::Ref<effects::TargetedCell>(cell));
				effects::TargetedCell::cells.put(cell->pos, cell);
			}
		}
	}

	buildFlagMaps();
	cleanWalls();
}

// Java: @Override public void storeInBundle(Bundle) (:485-507)
void Level::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(VERSION, GAME_VERSION_CODE);
	bundle.putInt(WIDTH, width_);
	bundle.putInt(HEIGHT, height_);
	bundle.putIntArray(MAP, toJavaIntArray(map));
	putBooleanArray(bundle, VISITED, visited);
	putBooleanArray(bundle, MAPPED, mapped);

	std::vector<spd::Bundlable*> transitionOut;
	transitionOut.reserve(transitions.vec().size());
	for (const spd::Ref<features::LevelTransition>& t : transitions.vec()) {
		transitionOut.push_back(t.get());
	}
	bundle.putCollection(TRANSITIONS, transitionOut);

	bundle.putBool(LOCKED, locked);

	// Java (:495-497): bundle.put(HEAPS, heaps.valueList()) etc.
	// SparseArray::valueList is ascending-key order, the libGDX IntMap order
	// the save format has always used (SparseArray.h documents it).
	std::vector<spd::Bundlable*> heapOut;
	for (const spd::Ref<items::Heap>& h : heaps.valueList()) {
		heapOut.push_back(h.get());
	}
	bundle.putCollection(HEAPS, heapOut);

	std::vector<spd::Bundlable*> plantOut;
	for (const spd::Ref<plants::Plant>& p : plants.valueList()) {
		plantOut.push_back(p.get());
	}
	bundle.putCollection(PLANTS, plantOut);

	std::vector<spd::Bundlable*> trapOut;
	for (const spd::Ref<traps::Trap>& t : traps.valueList()) {
		trapOut.push_back(t.get());
	}
	bundle.putCollection(TRAPS, trapOut);

	// Java (:498-500): the custom tilemaps are real Bundlables now.
	std::vector<spd::Bundlable*> customTileOut;
	customTileOut.reserve(customTiles.vec().size());
	for (const spd::Ref<tiles::CustomTilemap>& t : customTiles.vec()) {
		customTileOut.push_back(t.get());
	}
	bundle.putCollection(CUSTOM_TILES, customTileOut);

	std::vector<spd::Bundlable*> customTerrainOut;
	customTerrainOut.reserve(customTerrain.vec().size());
	for (const spd::Ref<tiles::CustomTilemap>& t : customTerrain.vec()) {
		customTerrainOut.push_back(t.get());
	}
	bundle.putCollection(CUSTOM_TERRAIN, customTerrainOut);

	std::vector<spd::Bundlable*> customWallOut;
	customWallOut.reserve(customWalls.vec().size());
	for (const spd::Ref<tiles::CustomTilemap>& t : customWalls.vec()) {
		customWallOut.push_back(t.get());
	}
	bundle.putCollection(CUSTOM_WALLS, customWallOut);

	// Java (:501): bundle.put(MOBS, mobs). A HashSet serialises in iteration
	// order; the port's HashSet is insertion-ordered and deterministic
	// (compat/java_map.h documents the ordering policy).
	std::vector<spd::Bundlable*> mobOut;
	for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
		mobOut.push_back(m.get());
	}
	bundle.putCollection(MOBS, mobOut);

	// Java: bundle.put( BLOBS, blobs.values() ). Blob is ported, so the real
	// values are written; putCollection writes each one's __className and its
	// Blob::storeInBundle payload.
	std::vector<spd::Bundlable*> blobOut;
	const spd::ArrayList<spd::Ref<actors::blobs::Blob>> blobValues =
		blobs.values();
	blobOut.reserve(blobValues.vec().size());
	for (const spd::Ref<actors::blobs::Blob>& b : blobValues.vec()) {
		blobOut.push_back(b.get());
	}
	bundle.putCollection(BLOBS, blobOut);

	bundle.putEnum(FEELING, FEELING_NAMES[static_cast<size_t>(feeling)]);

	std::vector<const spd::Class*> mobClasses = mobsToSpawn.vec();
	bundle.putClassArray(MOBS_TO_SPAWN,
	                     mobClasses.empty() ? nullptr : mobClasses.data(),
	                     mobClasses.size());

	// Java (:505): bundle.put("respawner", respawner). putBundlable writes
	// nothing for null, exactly like org.json's put(key, null).
	bundle.putBundlable(RESPAWNER, respawner.get());

	// Java (:506): bundle.put("targeted_cells", TargetedCell.cells.valueList());
	// The table is ascending-pos order (SparseArray::valueList), the libGDX
	// IntMap order the save format has always used.
	std::vector<spd::Bundlable*> targetedOut;
	for (effects::TargetedCell* const cell :
	     effects::TargetedCell::cells.valueList()) {
		targetedOut.push_back(cell);
	}
	bundle.putCollection(TARGETED_CELLS, targetedOut);
}

// ---------------------------------------------------------------------------
// Geometry accessors (:509-531)
// ---------------------------------------------------------------------------

// Java: public int tunnelTile() (:509-511)
int Level::tunnelTile() const {
	return feeling == Feeling::CHASM ? Terrain::EMPTY_SP : Terrain::EMPTY;
}

int Level::width() const { return width_; }
int Level::height() const { return height_; }
int Level::length() const { return length_; }

const char* Level::tilesTex() const { return nullptr; }
const char* Level::waterTex() const { return nullptr; }

// ---------------------------------------------------------------------------
// Subclass hooks (:537-551)
// ---------------------------------------------------------------------------

// Java: public Mob createMob() (:537-543)
//   if (mobsToSpawn == null || mobsToSpawn.isEmpty())
//       mobsToSpawn = MobSpawner.getMobRotation(Dungeon.depth);
//   return Reflection.newInstance(mobsToSpawn.remove(0));
spd::Ref<actors::mobs::Mob> Level::createMob() {
	if (mobsToSpawn.isEmpty()) {
		mobsToSpawn = actors::mobs::MobSpawner::getMobRotation(Dungeon::depth);
	}

	const spd::Class* const cls = mobsToSpawn.remove(0);
	if (cls == nullptr) {
		// Java: Reflection.newInstance(null) -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"Level::createMob(): mobsToSpawn holds a null class");
	}

	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Level::createMob(): registry factory for %s returned null",
			cls->name);
	}
	if (std::strcmp(raw->javaClassName(), cls->name) != 0) {
		// Java's `(Mob) Reflection.newInstance(...)` is a ClassCastException
		// when the entry constructs something else.
		spd::throwJavaException(
			"ClassCastException",
			"Level::createMob(): registry entry %s constructed %s", cls->name,
			raw->javaClassName());
	}
	return spd::Ref<actors::mobs::Mob>(static_cast<actors::mobs::Mob*>(raw));
}

void Level::rollForChampion(spd::Ref<actors::mobs::Mob> m) {
	if (!m) {
		spd::throwJavaException("NullPointerException",
		                        "Level::rollForChampion(null)");
	}
	actors::buffs::ChampionEnemy::rollForChampion(*m);
}

// ---------------------------------------------------------------------------
// Transitions (:553-594)
// ---------------------------------------------------------------------------

// Java: public int entrance() (:553-559)
int Level::entrance() {
	spd::Ref<features::LevelTransition> l = getTransition(std::nullopt);
	if (l != nullptr) {
		return l->cell();
	}
	return 0;
}

// Java: public int exit() (:561-567)
int Level::exit() {
	spd::Ref<features::LevelTransition> l =
		getTransition(features::LevelTransition::Type::REGULAR_EXIT);
	if (l != nullptr) {
		return l->cell();
	}
	return 0;
}

// Java: public LevelTransition getTransition(Type type) (:569-585)
spd::Ref<features::LevelTransition> Level::getTransition(
	std::optional<features::LevelTransition::Type> type) {
	if (transitions.isEmpty()) {
		return nullptr;
	}
	for (const spd::Ref<features::LevelTransition>& transition :
	     transitions.vec()) {
		// if we don't specify a type, prefer to return any entrance
		if (!type.has_value() &&
		    (transition->type == features::LevelTransition::Type::REGULAR_ENTRANCE ||
		     transition->type == features::LevelTransition::Type::BRANCH_ENTRANCE ||
		     transition->type == features::LevelTransition::Type::SURFACE)) {
			return transition;
		} else if (transition->type == type) {
			return transition;
		}
	}
	return type.has_value() ? getTransition(std::nullopt)
	                        : transitions.get(0);
}

// Java: public LevelTransition getTransition(int cell) (:587-594)
spd::Ref<features::LevelTransition> Level::getTransition(int cell) {
	for (const spd::Ref<features::LevelTransition>& transition :
	     transitions.vec()) {
		if (transition->inside(cell)) {
			return transition;
		}
	}
	return nullptr;
}

// Java: public boolean activateTransition(Hero, LevelTransition) (:596-612)
// `hero` is unused in the base body (the level subclasses use it).
bool Level::activateTransition(spd::Ref<actors::hero::Hero> hero,
                               spd::Ref<features::LevelTransition> transition) {
	(void)hero;
	if (locked) {
		return false;
	}

	beforeTransition();
	scenes::InterlevelScene::curTransition = transition;
	if (transition == nullptr) {
		// Java NPEs at transition.type (:604).
		spd::throwJavaException(
			"NullPointerException",
			"Level::activateTransition(): transition is null (Java NPEs at "
			"transition.type, Level.java:604)");
	}
	if (transition->type == features::LevelTransition::Type::REGULAR_EXIT ||
	    transition->type == features::LevelTransition::Type::BRANCH_EXIT) {
		scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::DESCEND;
	} else {
		scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::ASCEND;
	}
	watabou::noosa::Game::switchScene(&scenes::InterlevelScene::createScene);
	return true;
}

// Java: public static void beforeTransition() (:614-649)
void Level::beforeTransition() {
	if (Dungeon::hero == nullptr) {
		// Java dereferences Dungeon.hero immediately (:618).
		spd::throwJavaException(
			"NullPointerException",
			"Level::beforeTransition(): Dungeon.hero is null (Java NPEs at "
			"Dungeon.hero.buff, Level.java:618)");
	}
	actors::hero::Hero& hero = *Dungeon::hero;

	// time freeze effects need to resolve their pressed cells before
	// transitioning (:617-621).
	const spd::Ref<actors::buffs::Buff> timeFreeze = hero.buff(TIME_FREEZE);
	if (timeFreeze != nullptr) {
		static_cast<items::artifacts::TimekeepersHourglass::timeFreeze*>(
			timeFreeze.get())
			->disarmPresses();
	}
	const spd::Ref<actors::buffs::Buff> timeBubble = hero.buff(TIME_BUBBLE);
	if (timeBubble != nullptr) {
		static_cast<plants::Swiftthistle::TimeBubble*>(timeBubble.get())
			->disarmPresses();
	}

	// These buffs do not persist between floors (:623-632).
	const spd::Ref<actors::buffs::Buff> foodImmune = hero.buff(WARRIOR_FOOD_IMMUNITY);
	if (foodImmune != nullptr) foodImmune->detach();
	const spd::Ref<actors::buffs::Buff> arena = hero.buff(CHALLENGE_ARENA);
	if (arena != nullptr) arena->detach();
	const spd::Ref<actors::buffs::Buff> duel = hero.buff(DUEL_PARTICIPANT);
	if (duel != nullptr) duel->detach();
	// awareness also doesn't, honestly it's weird that it's a buff
	const spd::Ref<actors::buffs::Buff> awareness = hero.buff(AWARENESS);
	if (awareness != nullptr) awareness->detach();

	// stasis doesn't persist between floors if it is holding an immovable
	// ally (:634-639).
	actors::Char* const ally = actors::hero::spells::Stasis::getStasisAlly();
	if (actors::Char::hasProp(ally, actors::Char::Property::IMMOVABLE)) {
		const spd::Ref<actors::buffs::Buff> stasisBuff = hero.buff(STASIS_BUFF);
		if (stasisBuff == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Level::beforeTransition(): Dungeon.hero has no Stasis$"
				"StasisBuff while its immovable ally is stasised (Java NPEs, "
				"Level.java:637)");
		}
		stasisBuff->act();
		utils::GLog::w(messages::Messages::get(&kStasisBuffMessages, "left_behind"));
	}

	// spend the hero's partial turns, so the hero cannot take partial turns
	// between floors (:641-648).
	hero.spendToWhole();
	for (const spd::Ref<actors::Actor>& a : actors::Actor::all()) {
		// also adjust any other actors that are now ahead of the hero.
		if (a->cooldown() < hero.cooldown()) {
			a->spendToWhole();
		}
	}
}

// Java: public void seal() (:651-656)
void Level::seal() {
	if (!locked) {
		locked = true;
		// Java: Buff.affect(Dungeon.hero, LockedFloor.class); -- a null hero is
		// Java's NPE, kept by Buff::affect.
		actors::buffs::Buff::affect<actors::buffs::LockedFloor>(Dungeon::hero,
		                                                        LOCKED_FLOOR);
	}
}

// Java: public void unseal() (:658-665)
void Level::unseal() {
	if (locked) {
		locked = false;
		// Java: if (Dungeon.hero.buff(LockedFloor.class) != null)
		//           Dungeon.hero.buff(LockedFloor.class).detach();
		// A null hero is Java's NPE, kept by Buff::detach.
		actors::buffs::Buff::detach(Dungeon::hero, LOCKED_FLOOR);
	}
}

// Java: public ArrayList<Item> getItemsToPreserveFromSealedResurrect()
// (:667-688)
//
// Every branch is real now: HEAP items (a Bomb loses its fuse), each mob's
// PinCushion stuck items, and the hero's HeavyBoomerang$CircleBack when it is
// active on this depth. Virtual like Java: PrisonBossLevel @Overrides it.
spd::ArrayList<spd::Ref<items::Item>>
Level::getItemsToPreserveFromSealedResurrect() {
	spd::ArrayList<spd::Ref<items::Item>> preserved;

	// for (Heap h : heaps.valueList())
	//     if (h.type == Heap.Type.HEAP)
	//         for (Item i : h.items) {
	//             if (i instanceof Bomb) ((Bomb) i).fuse = null;
	//             items.add(i);
	//         }
	for (const spd::Ref<items::Heap>& heap : heaps.valueList()) {
		if (heap == nullptr) continue;
		if (heap->type == items::Heap::Type::HEAP) {
			for (const spd::Ref<items::Item>& item : heap->items) {
				if (item == nullptr) continue;
				if (item->isInstanceOf(BOMB)) {
					static_cast<items::bombs::Bomb*>(item.get())->fuse =
						nullptr;
				}
				preserved.add(item);
			}
		}
	}

	// for (Mob m : mobs)
	//     for (PinCushion b : m.buffs(PinCushion.class))
	//         items.addAll(b.getStuckItems());
	for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
		if (mob == nullptr) continue;
		for (const spd::Ref<actors::buffs::Buff>& buff :
		     mob->buffs(PIN_CUSHION)) {
			const spd::Ref<actors::buffs::PinCushion> cushion =
				std::static_pointer_cast<actors::buffs::PinCushion>(buff);
			for (const spd::Ref<items::weapon::missiles::MissileWeapon>&
			         stuck : cushion->getStuckItems()) {
				preserved.add(stuck);
			}
		}
	}

	// for (HeavyBoomerang.CircleBack b :
	//          Dungeon.hero.buffs(HeavyBoomerang.CircleBack.class))
	//     if (b.activeDepth() == Dungeon.depth) items.add(b.cancel());
	// Dungeon.hero through the port's Char view (it honours the test
	// provider); a null hero is Java's NPE.
	actors::Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Level::getItemsToPreserveFromSealedResurrect(): Dungeon.hero is "
			"null (Java NPEs at Dungeon.hero.buffs, Level.java:684)");
	}
	for (const spd::Ref<actors::buffs::Buff>& buff : hero->buffs(CIRCLE_BACK)) {
		const spd::Ref<items::weapon::missiles::HeavyBoomerang::CircleBack>
			circleBack = std::static_pointer_cast<
				items::weapon::missiles::HeavyBoomerang::CircleBack>(buff);
		if (circleBack->activeDepth() == Dungeon::depth) {
			preserved.add(circleBack->cancel());
		}
	}

	return preserved;
}

// ---------------------------------------------------------------------------
// Mob management (:720-800)
// ---------------------------------------------------------------------------

// Java: public int mobLimit() (:720-722) -- 0 in the base class.
int Level::mobLimit() const { return 0; }

// Java: public int mobCount() (:724-732)
//   float count = 0;
//   for (Mob mob : Dungeon.level.mobs.toArray(new Mob[0]))
//       if (mob.alignment == ENEMY && !mob.properties().contains(MINIBOSS))
//           count += mob.spawningWeight();
//   return Math.round(count);
int Level::mobCount() {
	float count = 0;
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Level::mobCount(): Dungeon.level is null");
	}
	// Java reads Dungeon.level.mobs (not this.mobs), through a snapshot.
	for (const spd::Ref<actors::mobs::Mob>& mob :
	     Dungeon::level->mobs.toArray()) {
		if (mob->alignment == actors::Char::Alignment::ENEMY &&
		    !mob->properties().contains(actors::Char::Property::MINIBOSS)) {
			count += mob->spawningWeight();
		}
	}
	return spd::Math::round(count);  // Java Math.round(float) -> int
}

// Java: public Mob findMob(int pos) (:734-741)
spd::Ref<actors::mobs::Mob> Level::findMob(int pos) {
	for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
		if (mob->pos == pos) {
			return mob;
		}
	}
	return nullptr;
}

// Java: public Actor addRespawner() (:745-756)
spd::Ref<actors::Actor> Level::addRespawner() {
	if (!respawner) {
		respawner = spd::makeRef<actors::mobs::MobSpawner>();
		actors::Actor::addDelayed(respawner, respawnCooldown());
	} else {
		actors::Actor::add(respawner);
		if (respawner->cooldown() > respawnCooldown()) {
			respawner->resetCooldown();
		}
	}
	return respawner;
}

// Java: public float respawnCooldown() (:758-774)
float Level::respawnCooldown() {
	float cooldown;
	if (Statistics::amuletObtained) {
		if (Dungeon::depth == 1) {
			// very fast spawns on floor 1! 0/2/4/6/8/10/12, etc.
			cooldown = static_cast<float>(mobCount()) * (TIME_TO_RESPAWN / 25.0f);
		} else {
			// respawn time is 5/5/10/15/20/25/25, etc.
			cooldown = static_cast<float>(spd::Math::round(spd::game::com::watabou::utils::GameMath::gate(
				TIME_TO_RESPAWN / 10.0f,
				static_cast<float>(mobCount()) * (TIME_TO_RESPAWN / 10.0f),
				TIME_TO_RESPAWN / 2.0f)));
		}
	} else if (feeling == Feeling::DARK) {
		cooldown = 2 * TIME_TO_RESPAWN / 3.0f;
	} else {
		cooldown = TIME_TO_RESPAWN;
	}
	return cooldown /
	       items::trinkets::DimensionalSundial::spawnMultiplierAtCurrentTime();
}

namespace {

// PathFinder.distance[n] with the port's documented out-of-range policy
// (PathFinder.h's distAt): Java indexes unchecked and throws beyond the map;
// the port reads "no such cell" as Integer.MAX_VALUE.
int32_t pathDistanceAt(int32_t n) {
	if (n < 0 || static_cast<size_t>(n) >= PathFinder::distance.size()) {
		return INT_MAX;
	}
	return PathFinder::distance[static_cast<size_t>(n)];
}

// Messages.get(ChampionEnemy.class, "warn"): ChampionEnemy has no static
// MessageClass accessor, so Java's superclass chain is spelled here
// (ChampionEnemy extends Buff extends Actor extends Object).
const messages::MessageClass* championEnemyMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const messages::MessageClass kBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
		&kActorClass};
	static const messages::MessageClass kChampionClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy",
		&kBuffClass};
	return &kChampionClass;
}

// ChampionEnemy.class for Char::buffs(Class).
const char* const kChampionEnemyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";

}  // namespace

// Java: public boolean spawnMob(int disLimit) (:776-800)
bool Level::spawnMob(int disLimit) {
	// Java dereferences Dungeon.hero directly (:777, :791); only Char-level
	// reads (pos, isAlive) are needed, so the heroChar seam answers them.
	actors::Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Level::spawnMob(): Dungeon.hero is null (Java NPEs at "
			"Dungeon.hero.pos, Level.java:777)");
	}

	// Java: PathFinder.buildDistanceMap(Dungeon.hero.pos,
	//                                   BArray.or(passable, avoid, null));
	PathFinder::buildDistanceMap(hero->pos,
	                             BArray::or_(passable, avoid, nullptr));

	const spd::Ref<actors::mobs::Mob> mob = createMob();

	rollForChampion(mob);
	if (mob->state != mob->PASSIVE) {
		mob->state = mob->WANDERING;
	}
	int tries = 30;
	do {
		mob->pos = randomRespawnCell(mob.get());
		tries--;
	} while ((mob->pos == -1 || pathDistanceAt(mob->pos) < disLimit) &&
	         tries > 0);

	if (hero->isAlive() && mob->pos != -1 &&
	    pathDistanceAt(mob->pos) >= disLimit) {
		scenes::GameScene::add(mob);
		// Java (:793-795): the champion warning line.
		if (!mob->buffs(kChampionEnemyName).isEmpty()) {
			utils::GLog::w(messages::Messages::get(
				championEnemyMessageClass(), "warn"));
		}
		return true;
	}
	return false;
}

// Java: public int randomRespawnCell(Char ch) (:802-818)
int Level::randomRespawnCell(actors::Char* ch) {
	if (length_ <= 0) {
		// Java: Random.Int(0) is 0 and heroFOV[0] on an empty array throws.
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::randomRespawnCell(): empty level");
	}
	int cell;
	int count = 0;
	do {
		if (++count > 30) {
			return -1;
		}
		cell = Random::Int(length_);
	} while ((Dungeon::level.get() == this && heroFOV[static_cast<size_t>(cell)] != 0) ||
	         passable[static_cast<size_t>(cell)] == 0 ||
	         (g_charLargeCheck(ch) && openSpace[static_cast<size_t>(cell)] == 0) ||
	         actors::Actor::findChar(cell) != nullptr);
	return cell;
}

// Java: public int randomDestination(Char ch) (:820-827)
int Level::randomDestination(actors::Char* ch) {
	if (length_ <= 0) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::randomDestination(): empty level");
	}
	int cell;
	do {
		cell = Random::Int(length_);
	} while (passable[static_cast<size_t>(cell)] == 0 ||
	         (g_charLargeCheck(ch) && openSpace[static_cast<size_t>(cell)] == 0));
	return cell;
}

// Java: public void addItemToSpawn(Item item) (:829-833)
void Level::addItemToSpawn(spd::Ref<items::Item> item) {
	if (item != nullptr) {
		itemsToSpawn.add(item);
	}
}

// Java: public Item findPrizeItem() (:835)
spd::Ref<items::Item> Level::findPrizeItem() {
	return findPrizeItem(nullptr);
}

// Java: public Item findPrizeItem(Class<? extends Item> match) (:837-863)
spd::Ref<items::Item> Level::findPrizeItem(const spd::Class* match) {
	if (itemsToSpawn.isEmpty()) {
		return nullptr;
	}

	if (match == nullptr) {
		// if we have a trinket catalyst, always return that first.
		// Java removes from the list while iterating and returns immediately,
		// so no ConcurrentModificationException; the index loop keeps the same
		// order without an invalidated iterator.
		for (int i = 0; i < itemsToSpawn.size(); i++) {
			const spd::Ref<items::Item> item = itemsToSpawn.get(i);
			if (item->isInstanceOf(TRINKET_CATALYST)) {
				itemsToSpawn.remove(item);
				return item;
			}
		}

		// Java: Item item = Random.element(itemsToSpawn);
		//       itemsToSpawn.remove(item); return item;
		// (non-empty: the isEmpty() check above returned early).
		const spd::Ref<items::Item> item = *Random::element(itemsToSpawn.vec());
		itemsToSpawn.remove(item);
		return item;
	}

	for (const spd::Ref<items::Item>& item : itemsToSpawn.vec()) {
		// Java: match.isInstance(item) -- with no RTTI the item answers the
		// Java class hierarchy question by name (Item::isInstanceOf).
		if (item->isInstanceOf(match->name)) {
			itemsToSpawn.remove(item);
			return item;
		}
	}

	return nullptr;
}

// ---------------------------------------------------------------------------
// Flag maps (:865-968)
// ---------------------------------------------------------------------------

// Java: public void buildFlagMaps() (:865-913)
void Level::buildFlagMaps() {
	if (map.size() != static_cast<size_t>(length_)) {
		// Java indexes map[i] for i < length() and would throw if a restored
		// map is shorter.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Level::buildFlagMaps(): map has %d entries, level length is %d",
			static_cast<int>(map.size()), length_);
	}
	for (int i = 0; i < length(); i++) {
		const int32_t flags = terrainFlags(map[static_cast<size_t>(i)]);
		passable[static_cast<size_t>(i)] = (flags & Terrain::PASSABLE) != 0;
		losBlocking[static_cast<size_t>(i)] = (flags & Terrain::LOS_BLOCKING) != 0;
		flamable[static_cast<size_t>(i)] = (flags & Terrain::FLAMABLE) != 0;
		secret[static_cast<size_t>(i)] = (flags & Terrain::SECRET) != 0;
		solid[static_cast<size_t>(i)] = (flags & Terrain::SOLID) != 0;
		avoid[static_cast<size_t>(i)] = (flags & Terrain::AVOID) != 0;
		water[static_cast<size_t>(i)] = (flags & Terrain::LIQUID) != 0;
		pit[static_cast<size_t>(i)] = (flags & Terrain::PIT) != 0;
	}

	// Java calls onBuildFlagMaps() on EVERY blob; the port only calls the
	// active ones (volume > 0). Every ported override (Web) guards on volume
	// itself, so the result is identical. A future blob that must run at
	// volume 0 would have to revisit this condition.
	for (const auto& entry : blobs) {
		const spd::Ref<actors::blobs::Blob>& blob = entry.value;
		if (blob != nullptr && blob->volume > 0) {
			blob->onBuildFlagMaps(*this);
		}
	}

	const int lastRow = length() - width();
	for (int i = 0; i < width(); i++) {
		passable[static_cast<size_t>(i)] = avoid[static_cast<size_t>(i)] = 0;
		losBlocking[static_cast<size_t>(i)] = solid[static_cast<size_t>(i)] = 1;
		passable[static_cast<size_t>(lastRow + i)] =
			avoid[static_cast<size_t>(lastRow + i)] = 0;
		losBlocking[static_cast<size_t>(lastRow + i)] =
			solid[static_cast<size_t>(lastRow + i)] = 1;
	}
	for (int i = width(); i < lastRow; i += width()) {
		passable[static_cast<size_t>(i)] = avoid[static_cast<size_t>(i)] = 0;
		losBlocking[static_cast<size_t>(i)] = solid[static_cast<size_t>(i)] = 1;
		passable[static_cast<size_t>(i + width() - 1)] =
			avoid[static_cast<size_t>(i + width() - 1)] = 0;
		losBlocking[static_cast<size_t>(i + width() - 1)] =
			solid[static_cast<size_t>(i + width() - 1)] = 1;
	}

	// an open space is large enough to fit large mobs. A space is open when it
	// is open/passable and there is an open/passable corner with both adjacent
	// cells open/passable.
	for (int i = 0; i < length(); i++) {
		openSpace[static_cast<size_t>(i)] = 0;
		if (!solid[static_cast<size_t>(i)] || passable[static_cast<size_t>(i)]) {
			for (int j = 1; j < static_cast<int>(PathFinder::CIRCLE8.size());
			     j += 2) {
				const int a = i + PathFinder::CIRCLE8[static_cast<size_t>(j % 8)];
				const int b =
					i + PathFinder::CIRCLE8[static_cast<size_t>((j + 1) % 8)];
				const int c =
					i + PathFinder::CIRCLE8[static_cast<size_t>((j + 2) % 8)];
				if ((!flagAt(solid, a) || flagAt(passable, a)) &&
				    (!flagAt(solid, b) || flagAt(passable, b)) &&
				    (!flagAt(solid, c) || flagAt(passable, c))) {
					openSpace[static_cast<size_t>(i)] = 1;
					break;
				}
			}
		}
	}
}

// Java: public void updateOpenSpace(int cell) (:916-934) -- updates the cell
// itself and its neighbours.
void Level::updateOpenSpace(int cell) {
	if (solid.size() != static_cast<size_t>(length_)) {
		// Java would throw on the first index into an unbuilt array.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Level::updateOpenSpace(): solid has %d entries, length is %d "
			"(buildFlagMaps() has not run)",
			static_cast<int>(solid.size()), length_);
	}
	for (int i : PathFinder::NEIGHBOURS9) {
		if (insideMap(cell + i)) {
			if (solid[static_cast<size_t>(cell + i)]) {
				openSpace[static_cast<size_t>(cell + i)] = 0;
			} else {
				for (int j = 1; j < static_cast<int>(PathFinder::CIRCLE8.size());
				     j += 2) {
					const int a = cell + i +
						PathFinder::CIRCLE8[static_cast<size_t>(j)];
					if (solid[static_cast<size_t>(a)]) {
						openSpace[static_cast<size_t>(cell + i)] = 0;
					} else if (!solid[static_cast<size_t>(
								   cell + i +
								   PathFinder::CIRCLE8[static_cast<size_t>((j + 1) % 8)])] &&
					           !solid[static_cast<size_t>(
								   cell + i +
								   PathFinder::CIRCLE8[static_cast<size_t>((j + 2) % 8)])]) {
						openSpace[static_cast<size_t>(cell + i)] = 1;
						break;
					}
				}
			}
		}
	}
}

// Java: public void destroy(int pos) (:936-947)
void Level::destroy(int pos) {
	if (pos < 0 || pos >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::destroy(%d): length %d", pos, length_);
	}
	// if raw tile type is flammable or empty
	const int terr = map[static_cast<size_t>(pos)];
	if (terr == Terrain::EMPTY || terr == Terrain::EMPTY_DECO ||
	    (terrainFlags(map[static_cast<size_t>(pos)]) & Terrain::FLAMABLE) != 0) {
		set(pos, Terrain::EMBERS);
	}
	// Java: Blob web = blobs.get(Web.class); if (web != null) web.clear(pos);
	const spd::Ref<actors::blobs::Blob> web = blobs.get(spd::findClass(WEB));
	if (web != nullptr) {
		web->clear(pos);
	}
}

// Java: public void cleanWalls() (:949-968)
void Level::cleanWalls() {
	if (map.size() != static_cast<size_t>(length_)) {
		// Java indexes map[n] for n < length() and would throw.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Level::cleanWalls(): map has %d entries, level length is %d",
			static_cast<int>(map.size()), length_);
	}
	if (discoverable.size() != static_cast<size_t>(length_)) {
		discoverable.assign(static_cast<size_t>(length_), 0);
	}

	for (int i = 0; i < length(); i++) {
		bool d = false;

		for (int j = 0; j < static_cast<int>(PathFinder::NEIGHBOURS9.size());
		     j++) {
			const int n = i + PathFinder::NEIGHBOURS9[static_cast<size_t>(j)];
			if (n >= 0 && n < length() &&
			    map[static_cast<size_t>(n)] != Terrain::WALL &&
			    map[static_cast<size_t>(n)] != Terrain::WALL_DECO) {
				d = true;
				break;
			}
		}

		discoverable[static_cast<size_t>(i)] = d ? 1 : 0;
	}
}

// Java: public static void set(int cell, int terrain) (:970-972) -- delegates
// with Dungeon.level.
void Level::set(int cell, int terrain) {
	set(cell, terrain, Dungeon::level.get());
}

// Java: public static void set(int cell, int terrain, Level level) (:974-982)
void Level::set(int cell, int terrain, Level* level) {
	if (level == nullptr) {
		// Java: Painter.set dereferences level -> NPE.
		spd::throwJavaException("NullPointerException",
		                        "Level::set(): level is null");
	}
	if (cell < 0 || cell >= level->length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::set(%d): length %d", cell,
		                        level->length_);
	}
	// Java: Painter.set(level, cell, terrain); -- whose whole body is
	// `level.map[cell] = value;` (Painter.java:42-44). Painter is not ported
	// and has nothing else to contribute to this call.
	level->map[static_cast<size_t>(cell)] = terrain;

	if (terrain != Terrain::TRAP && terrain != Terrain::SECRET_TRAP &&
	    terrain != Terrain::INACTIVE_TRAP) {
		level->traps.remove(cell);
	}

	level->updateCellFlags(cell);
}

// Java: public void updateCellFlags(int cell) (:984-1008)
void Level::updateCellFlags(int cell) {
	if (cell < 0 || cell >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::updateCellFlags(%d): length %d", cell,
		                        length_);
	}
	const int terrain = map[static_cast<size_t>(cell)];

	const int32_t flags = terrainFlags(terrain);
	passable[static_cast<size_t>(cell)] = (flags & Terrain::PASSABLE) != 0;
	losBlocking[static_cast<size_t>(cell)] = (flags & Terrain::LOS_BLOCKING) != 0;
	flamable[static_cast<size_t>(cell)] = (flags & Terrain::FLAMABLE) != 0;
	secret[static_cast<size_t>(cell)] = (flags & Terrain::SECRET) != 0;
	solid[static_cast<size_t>(cell)] = (flags & Terrain::SOLID) != 0;
	avoid[static_cast<size_t>(cell)] = (flags & Terrain::AVOID) != 0;
	pit[static_cast<size_t>(cell)] = (flags & Terrain::PIT) != 0;
	water[static_cast<size_t>(cell)] = terrain == Terrain::WATER;

	// Java: if (this instanceof SewerLevel) -- an inheritance test. The port
	// has no class hierarchy in the registry, so it compares the exact class
	// name; no Level subclass is ported, so nothing matches today. When
	// SewerLevel lands and has subclasses, this needs a proper isInstanceOf.
	if (std::strcmp(javaClassName(), SEWER_LEVEL) == 0) {
		if (map[static_cast<size_t>(cell)] == Terrain::REGION_DECO ||
		    map[static_cast<size_t>(cell)] == Terrain::REGION_DECO_ALT) {
			flamable[static_cast<size_t>(cell)] = 1;
		}
	}

	// Same volume gate as buildFlagMaps(): Java calls every blob, the port
	// calls the active ones, and Web guards on volume anyway.
	for (const auto& entry : blobs) {
		const spd::Ref<actors::blobs::Blob>& blob = entry.value;
		if (blob != nullptr && blob->volume > 0) {
			blob->onUpdateCellFlags(*this, cell);
		}
	}

	updateOpenSpace(cell);
}

// ---------------------------------------------------------------------------
// Items and traps (:1010-1230)
// ---------------------------------------------------------------------------

// Java: public Heap drop(Item item, int cell) (:1010-1055)
spd::Ref<items::Heap> Level::drop(spd::Ref<items::Item> item, int cell) {
	// Java: if (item == null || Challenges.isItemBlocked(item)) -- create a
	// dummy heap, give it a dummy sprite, don't add it to the game, return it.
	// The ItemSprite is the unported visual layer and carries no game state.
	// (Before any map access, exactly like Java.)
	if (item == nullptr ||
	    Challenges::isItemBlocked(item->isInstanceOf(DEWDROP))) {
		return spd::makeRef<items::Heap>();
	}

	if (cell < 0 || static_cast<size_t>(cell) >= map.size()) {
		// Java indexes map[cell] unchecked below; a bad cell is an AIOOBE.
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::drop(%d): length %d", cell, length_);
	}

	spd::Ref<items::Heap> heap = heaps.get(cell);
	if (heap == nullptr) {
		heap = spd::makeRef<items::Heap>();
		heap->seen = Dungeon::level.get() == this &&
		             checkedFovGet(heroFOV, cell, "Level::drop");
		heap->pos = cell;
		heap->drop(item);
		if (map[static_cast<size_t>(cell)] == Terrain::CHASM ||
		    (Dungeon::level != nullptr &&
		     pit[static_cast<size_t>(cell)] != 0)) {
			Dungeon::dropToChasm(item);
			// Java: GameScene.discard(heap) -- sprite-only.
		} else {
			heaps.put(cell, heap);
			// Java: GameScene.add(heap) -- sets autoExplored when a scene
			// exists and adds the sprite (scene layer, see the seam).
			if (g_gameSceneCheck()) {
				heap->autoExplored = true;
			}
		}
	} else if (heap->type == items::Heap::Type::LOCKED_CHEST ||
	           heap->type == items::Heap::Type::CRYSTAL_CHEST) {
		// Java: int n; do { n = cell + NEIGHBOURS8[Random.Int(8)];
		//       } while (!passable[n] && !avoid[n]); return drop(item, n);
		int n;
		do {
			n = cell + spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8[
						   static_cast<size_t>(Random::Int(8))];
			if (n < 0 || static_cast<size_t>(n) >= passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Level::drop(%d): neighbour %d outside the map", cell, n);
			}
		} while (passable[static_cast<size_t>(n)] == 0 &&
		         avoid[static_cast<size_t>(n)] == 0);
		return drop(item, n);
	} else {
		heap->drop(item);
	}

	// Java: if (Dungeon.level != null && scene instanceof GameScene)
	//           pressCell(cell);
	if (Dungeon::level != nullptr && g_gameSceneCheck()) {
		pressCell(cell);
	}

	return heap;
}

// Java: public Plant plant( Plant.Seed seed, int pos ) (:1057-1093)
spd::Ref<plants::Plant> Level::plant(plants::Plant::Seed& seed, int pos) {
	const spd::Ref<plants::Plant> existing = plants.get(pos);
	if (existing != nullptr) {
		existing->wither();
	}

	if (pos < 0 || static_cast<size_t>(pos) >= map.size()) {
		// Java indexes map[pos] unchecked; a bad cell is an AIOOBE.
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::plant(%d): length %d", pos, length_);
	}

	// Java (:1064-1071): bare dirt under the seed becomes grass.
	const int terrain = map[static_cast<size_t>(pos)];
	if (terrain == Terrain::HIGH_GRASS || terrain == Terrain::FURROWED_GRASS ||
	    terrain == Terrain::EMPTY || terrain == Terrain::EMBERS ||
	    terrain == Terrain::EMPTY_DECO) {
		set(pos, Terrain::GRASS, this);
		scenes::GameScene::updateMap(pos);
	}

	// Java: we have to get this far as grass placement has RNG implications
	// in levelgen (:1074-1077).
	if (Dungeon::isChallenged(Challenges::NO_HERBALISM)) {
		return nullptr;
	}

	const spd::Ref<plants::Plant> plant = seed.couch(pos, this);
	plants.put(pos, plant);

	scenes::GameScene::plantSeed(pos);

	// Java (:1083-1090): an in-range Lotus triggers a plant that lands on a
	// char immediately.
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const c = a->asChar();
		if (c != nullptr && std::strcmp(c->javaClassName(), LOTUS) == 0) {
			items::wands::WandOfRegrowth::Lotus* const lotus =
				static_cast<items::wands::WandOfRegrowth::Lotus*>(c);
			if (lotus->inRange(pos) &&
			    actors::Actor::findChar(pos) != nullptr) {
				plant->trigger();
				return nullptr;
			}
		}
	}

	return plant;
}

// Java: public void uproot(int pos) (:1095-1098)
void Level::uproot(int pos) {
	plants.remove(pos);
	// Java: GameScene.updateMap(pos) -- rendering only, no headless state.
}

// Java: public Trap setTrap(Trap trap, int pos) (:1100-1109)
spd::Ref<traps::Trap> Level::setTrap(spd::Ref<traps::Trap> trap, int pos) {
	if (!trap) {
		// Java: trap.set(pos) on null -> NullPointerException.
		spd::throwJavaException("NullPointerException",
		                        "Level::setTrap(null, %d)", pos);
	}
	if (traps.containsKey(pos)) {
		traps.remove(pos);
	}
	trap->set(pos);
	traps.put(pos, trap);
	// Java: GameScene.updateMap(pos) -- rendering only.
	return trap;
}

// Java: public void disarmTrap(int pos) (:1111-1114)
void Level::disarmTrap(int pos) {
	set(pos, Terrain::INACTIVE_TRAP);
	// Java: GameScene.updateMap(pos) -- rendering only.
}

// Java: public void discover(int cell) (:1116-1122)
void Level::discover(int cell) {
	if (cell < 0 || cell >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::discover(%d): length %d", cell, length_);
	}
	set(cell, Terrain::discover(map[static_cast<size_t>(cell)]));
	if (traps.containsKey(cell)) {
		// Java: Trap trap = traps.get(cell); if (trap != null) trap.reveal();
		const spd::Ref<traps::Trap> trap = traps.get(cell);
		if (trap != nullptr) {
			trap->reveal();
		}
	}
	// Java: GameScene.updateMap(cell) -- rendering only.
}

// Java: public boolean setCellToWater(boolean includeTraps, int cell)
// (:1124-1157)
bool Level::setCellToWater(bool includeTraps, int cell) {
	if (cell < 0 || cell >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::setCellToWater(%d): length %d", cell,
		                        length_);
	}

	// Java (:1128-1139): if a custom tilemap is over that cell, ask whether it
	// allows water. CustomTilemap::allowWater is non-virtual in the port and
	// calls the base image(), so a subclass's image() shadow does not
	// dispatch here yet -- documented in CustomTilemap.h (same result while
	// no texture is loaded: image() is null, so allowWater is true).
	const Point p = cellToPoint(cell);
	for (const spd::Ref<tiles::CustomTilemap>& cust : customTiles.vec()) {
		if (cust == nullptr) continue;
		Point custPoint = p;
		custPoint.x -= cust->tileX;
		custPoint.y -= cust->tileY;
		if (custPoint.x >= 0 && custPoint.y >= 0 &&
		    custPoint.x < cust->tileW && custPoint.y < cust->tileH) {
			if (!cust->allowWater(custPoint.x, custPoint.y)) {
				return false;
			}
		}
	}

	const int terr = map[static_cast<size_t>(cell)];
	if (terr == Terrain::EMPTY || terr == Terrain::GRASS ||
	    terr == Terrain::EMBERS || terr == Terrain::EMPTY_SP ||
	    terr == Terrain::HIGH_GRASS || terr == Terrain::FURROWED_GRASS ||
	    terr == Terrain::EMPTY_DECO) {
		set(cell, Terrain::WATER);
		// Java: GameScene.updateMap(cell) -- rendering only.
		return true;
	} else if (includeTraps &&
	           (terr == Terrain::SECRET_TRAP || terr == Terrain::TRAP ||
	            terr == Terrain::INACTIVE_TRAP)) {
		set(cell, Terrain::WATER);
		traps.remove(cell);
		// Java: GameScene.updateMap(cell) -- rendering only.
		return true;
	}

	return false;
}

// Java: public int fallCell(boolean fallIntoPit) (:1159-1167)
int Level::fallCell(bool fallIntoPit) {
	(void)fallIntoPit;  // unused in Java too
	int result;
	do {
		result = randomRespawnCell(nullptr);
		if (result == -1) return -1;
	} while (traps.containsKey(result) || findMob(result) != nullptr);
	return result;
}

// Java: public void occupyCell(Char ch) (:1169-1230).
//
// PORTED in full: the Web block, the SacrificialFire Marked block, the
// Burning/Ooze act() calls on water, the hero RejuvenatingSteps talent branch,
// the plain-floor control flow, Chasm on pits (heroFall/mobFall), Door on
// doors (flying and through pressCell), the Piranha/PhantomPiranha dry-land
// death, and the hero/sprite-free branches.
void Level::occupyCell(actors::Char& ch) {
	if (ch.pos < 0 || ch.pos >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::occupyCell(): Char.pos %d outside the level",
		                        ch.pos);
	}

	// Java: if (!ch.isImmune(Web.class) && Blob.volumeAt(ch.pos, Web.class) > 0){
	//             blobs.get(Web.class).clear(ch.pos);
	//             Web.affectChar( ch );
	//         }
	// isImmune takes the effect's Class in Java; the port's class token is
	// Char::DamageSource from a bare dotted name (Char.h documents why).
	const spd::Class* const webClass = spd::findClass(WEB);
	if (!ch.isImmune(actors::Char::DamageSource(WEB)) &&
	    actors::blobs::Blob::volumeAt(ch.pos, webClass) > 0) {
		const spd::Ref<actors::blobs::Blob> web = blobs.get(webClass);
		if (web == nullptr) {
			// Java: blobs.get(Web.class).clear(...) -- NPE when absent. It
			// cannot be absent after volumeAt > 0, but keep Java's failure.
			spd::throwJavaException(
				"NullPointerException",
				"Level::occupyCell(): Web volume at %d without a Web blob",
				ch.pos);
		}
		web->clear(ch.pos);
		actors::blobs::Web::affectChar(ch);
	}

	// Java: if (Blob.volumeAt(ch.pos, SacrificialFire.class) > 0
	//           && ch.buff(SacrificialFire.Marked.class) == null) {
	//         if (Dungeon.level.heroFOV[ch.pos])
	//             CellEmitter.get(ch.pos).burst(SacrificialParticle.FACTORY, 5);
	//         Buff.prolong(ch, SacrificialFire.Marked.class,
	//                      SacrificialFire.Marked.DURATION);
	//       }
	if (actors::blobs::Blob::volumeAt(
			ch.pos, spd::findClass(SACRIFICIAL_FIRE)) > 0 &&
	    ch.buff(SACRIFICIAL_FIRE_MARKED) == nullptr) {
		// The heroFOV particle burst is VFX only.
		if (ch.weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Level::occupyCell(): %s has no shared owner, so "
				"Buff::prolong cannot take a Ref<Char> "
				"(Level.java:1175-1180)",
				ch.javaClassName());
		}
		actors::buffs::Buff::prolong<actors::blobs::SacrificialFire::Marked>(
			ch.shared_from_this(), SACRIFICIAL_FIRE_MARKED,
			actors::blobs::SacrificialFire::Marked::DURATION);
	}

	if (!ch.flying) {
		// Java (:1184-1192): "we call act here instead of detach in case the
		// debuffs haven't managed to deal dmg once yet".
		if (map[static_cast<size_t>(ch.pos)] == Terrain::WATER) {
			// Java's `ch.buff(Burning.class).act()` is an unchecked cast;
			// buff() matches the exact class and Burning/Ooze have no
			// subclasses.
			const spd::Ref<actors::buffs::Buff> burning = ch.buff(BURNING);
			if (burning != nullptr) {
				std::static_pointer_cast<actors::buffs::Burning>(burning)->act();
			}
			const spd::Ref<actors::buffs::Buff> ooze = ch.buff(OOZE);
			if (ooze != nullptr) {
				std::static_pointer_cast<actors::buffs::Ooze>(ooze)->act();
			}
		}

		// Java (:1194-1208): grass/embers + ch == Dungeon.hero + the
		// RejuvenatingSteps talent, with no cooldown active.
		if ((map[static_cast<size_t>(ch.pos)] == Terrain::GRASS ||
		     map[static_cast<size_t>(ch.pos)] == Terrain::EMBERS) &&
		    &ch == Dungeon::heroChar()) {
			if (Dungeon::hero == nullptr) {
				// Java dereferences Dungeon.hero (:1195).
				spd::throwJavaException(
					"NullPointerException",
					"Level::occupyCell(): Dungeon.hero is null (Java NPE'd at "
					"Dungeon.hero.hasTalent, Level.java:1195)");
			}
			actors::hero::Hero& hero = *Dungeon::hero;
			if (hero.hasTalent(actors::hero::Talent::REJUVENATING_STEPS) &&
			    ch.buff(REJUVENATING_STEPS_COOLDOWN) == nullptr) {
				if (!actors::buffs::Regeneration::regenOn()) {
					set(ch.pos, Terrain::FURROWED_GRASS);
				} else {
					const spd::Ref<actors::buffs::Buff> furrow =
						ch.buff(REJUVENATING_STEPS_FURROW);
					if (furrow != nullptr &&
					    std::static_pointer_cast<actors::hero::talent::
						    RejuvenatingStepsFurrow>(furrow)
							    ->count() >= 200.0f) {
						set(ch.pos, Terrain::FURROWED_GRASS);
					} else {
						set(ch.pos, Terrain::HIGH_GRASS);
						// Java: Buff.count(ch, RejuvenatingStepsFurrow.class,
						//                   3 - points).
						actors::buffs::Buff::count<
							actors::hero::talent::RejuvenatingStepsFurrow>(
							charRef(ch, "Level::occupyCell"),
							REJUVENATING_STEPS_FURROW,
							static_cast<float>(
								3 - hero.pointsInTalent(
								        actors::hero::Talent::
								            REJUVENATING_STEPS)));
					}
				}
				scenes::GameScene::updateMap(ch.pos);
				// Java: Buff.affect(ch, RejuvenatingStepsCooldown.class,
				//                   15f - 5f*points).
				actors::buffs::Buff::affect<
					actors::hero::talent::RejuvenatingStepsCooldown>(
					charRef(ch, "Level::occupyCell"),
					REJUVENATING_STEPS_COOLDOWN,
					15.0f - 5.0f * static_cast<float>(
						               hero.pointsInTalent(
						                   actors::hero::Talent::
						                       REJUVENATING_STEPS)));
			}
		}

		// Java: if (pit[ch.pos]) {
		//           if (ch == Dungeon.hero) Chasm.heroFall(ch.pos);
		//           else if (ch instanceof Mob) Chasm.mobFall((Mob)ch);
		//           return;
		//       }
		if (pit[static_cast<size_t>(ch.pos)]) {
			if (&ch == Dungeon::heroChar()) {
				features::Chasm::heroFall(ch.pos);
			} else if (ch.asHero() == nullptr) {
				// `ch instanceof Mob`: Hero and Mob are the only direct Char
				// subclasses (the CorrosionTrap convention). The downcast is
				// Java's `(Mob) ch` and is safe once the hierarchy check
				// passed.
				features::Chasm::mobFall(
					std::static_pointer_cast<actors::mobs::Mob>(
						ch.shared_from_this()));
			}
			return;
		}

		// Java: pressCell(ch.pos, ch instanceof Hero || ch instanceof Sheep)
		const bool hard = &ch == Dungeon::heroChar() ||
		                  isNamed(&ch, HERO_CLASS) || isNamed(&ch, SHEEP);
		pressCell(ch.pos, hard);
	} else {
		if (map[static_cast<size_t>(ch.pos)] == Terrain::DOOR) {
			features::Door::enter(ch.pos);
		}
	}

	// Keep the hand-registered mob TUs linked (see the thunks above).
	(void)kLinkPiranha;
	(void)kLinkPhantomPiranha;
	(void)kLinkSheep;
	(void)kLinkSacrificialFire;
	(void)kLinkSacrificialFireMarked;

	// Java: if (ch.isAlive() && ch instanceof Piranha && !water[ch.pos])
	//           ((Piranha) ch).dieOnLand();
	// Piranha has no subclasses beyond PhantomPiranha, so the exact dotted
	// name is the full instanceof answer without RTTI.
	const char* const chName = ch.javaClassName();
	const bool isPiranha = std::strcmp(chName, PIRANHA) == 0 ||
	                       std::strcmp(chName, PHANTOM_PIRANHA) == 0;
	if (ch.isAlive() && isPiranha && !water[static_cast<size_t>(ch.pos)]) {
		static_cast<actors::mobs::Piranha&>(ch).dieOnLand();
	}
}

// Java: public void pressCell(int cell) (:1233-1235)
void Level::pressCell(int cell) {
	pressCell(cell, true);
}

// Java: private void pressCell(int cell, boolean hard) (:1239-1315).
//
// FULLY PORTED: the map switch (hidden/visible trap, high grass, well, door),
// the hero-buff reads, the trap block (TimeBubble/timeFreeze delayed press,
// the hero interrupt, Trap::trigger), the plant press and the hard-press Web
// clearing. Trap::trigger()'s Bestiary calls are real since Wave 64 lane B
// (journal::Bestiary is ported).
void Level::pressCell(int cell, bool hard) {
	if (cell < 0 || cell >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::pressCell(%d): outside the level", cell);
	}

	// Java: Trap trap = null;
	spd::Ref<traps::Trap> trap;

	switch (map[static_cast<size_t>(cell)]) {
	case Terrain::SECRET_TRAP:
		if (hard) {
			trap = traps.get(cell);
			// Java: GLog.i(Messages.get(Level.class, "hidden_trap",
			//                        trap.name()));
			if (trap == nullptr) {
				// Java dereferences the null trap at trap.name().
				spd::throwJavaException(
					"NullPointerException",
					"Level::pressCell(%d): no trap on a SECRET_TRAP cell "
					"(Java NPE'd at trap.name(), Level.java:1248)",
					cell);
			}
			utils::GLog::i(messages::Messages::get(
				spd::String(levelMessageKey("hidden_trap").c_str()),
				trap->name()));
		}
		break;

	case Terrain::TRAP:
		trap = traps.get(cell);
		break;

	case Terrain::HIGH_GRASS:
	case Terrain::FURROWED_GRASS:
		features::HighGrass::trample(*this, cell);
		break;

	case Terrain::WELL:
		actors::blobs::WellWater::affectCell(cell);
		break;

	case Terrain::DOOR:
		features::Door::enter(cell);
		break;
	}

	// Java: TimekeepersHourglass.timeFreeze timeFreeze =
	//           Dungeon.hero.buff(TimekeepersHourglass.timeFreeze.class);
	//       Swiftthistle.TimeBubble bubble =
	//           Dungeon.hero.buff(Swiftthistle.TimeBubble.class);
	// Both buffs are read before the trap/plant blocks. A null hero is
	// tolerated for the reads (the headless test world); Java would NPE at
	// Dungeon.hero.buff.
	actors::Char* const hero = Dungeon::heroChar();
	const spd::Ref<actors::buffs::Buff> timeFreeze =
		hero == nullptr ? nullptr : hero->buff(TIME_FREEZE);
	const spd::Ref<actors::buffs::Buff> timeBubble =
		hero == nullptr ? nullptr : hero->buff(TIME_BUBBLE);

	// Java (:1276-1294): a found trap is delayed by a time bubble/freeze,
	// otherwise the hero is interrupted and the trap triggers.
	if (trap != nullptr) {
		if (timeBubble != nullptr) {
			watabou::noosa::Sample::instance().play(Assets::Sounds::TRAP);
			discover(cell);
			static_cast<plants::Swiftthistle::TimeBubble*>(timeBubble.get())
				->setDelayedPress(cell);
		} else if (timeFreeze != nullptr) {
			watabou::noosa::Sample::instance().play(Assets::Sounds::TRAP);
			discover(cell);
			static_cast<items::artifacts::TimekeepersHourglass::timeFreeze*>(
				timeFreeze.get())
				->setDelayedPress(cell);
		} else {
			if (Dungeon::hero == nullptr) {
				// Java dereferences Dungeon.hero here (:1288).
				spd::throwJavaException(
					"NullPointerException",
					"Level::pressCell(%d): Dungeon.hero is null (Java NPE'd "
					"at Dungeon.hero.pos, Level.java:1288)",
					cell);
			}
			if (Dungeon::hero->pos == cell) {
				Dungeon::hero->interrupt();
			}
			trap->trigger();
		}
	}

	// Java: Plant plant = plants.get( cell );
	//       if (plant != null) {
	//           if (bubble != null){ Sample...; bubble.setDelayedPress(cell); }
	//           else if (timeFreeze != null){ Sample...; ... }
	//           else { plant.trigger(); }
	//       }
	const spd::Ref<plants::Plant> plant = plants.get(cell);
	if (plant != nullptr) {
		if (timeBubble != nullptr) {
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::TRAMPLE, 1.0f,
				Random::Float(0.96f, 1.05f));
			static_cast<plants::Swiftthistle::TimeBubble*>(
				timeBubble.get())
				->setDelayedPress(cell);
		} else if (timeFreeze != nullptr) {
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::TRAMPLE, 1.0f,
				Random::Float(0.96f, 1.05f));
			static_cast<items::artifacts::TimekeepersHourglass::timeFreeze*>(
				timeFreeze.get())
				->setDelayedPress(cell);
		} else {
			plant->trigger();
		}
	}

	// Java: if (hard && Blob.volumeAt(cell, Web.class) > 0)
	//             blobs.get(Web.class).clear(cell);
	if (hard &&
	    actors::blobs::Blob::volumeAt(cell, spd::findClass(WEB)) > 0) {
		const spd::Ref<actors::blobs::Blob> web =
			blobs.get(spd::findClass(WEB));
		if (web == nullptr) {
			// Java's blobs.get(Web.class).clear(cell) NPEs when absent; it
			// cannot be absent after volumeAt > 0, but keep the failure.
			spd::throwJavaException(
				"NullPointerException",
				"Level::pressCell(%d): Web volume without a Web blob", cell);
		}
		web->clear(cell);
	}
}

// Java: public void updateFieldOfView(Char c, boolean[] fieldOfView)
// (:1321-1535).
//
// PORTED in full: the sighted check; the LOS-blocking source (grass
// see-through for the Hero/WARDEN, YogFist.SoiledFist and GnollGeomancer, the
// MiningLevel/FUNGI quest guard, SmokeScreen's shrouding fog); the
// ShadowCaster call with the hero's FARSIGHT/EyeOfNewt range; the
// MindVision/MagicalSight sense radius; the rounding copy; SpiritHawk's
// EAGLE_EYE reveal; the hero's mind-vision/awareness/heap-seen block; and the
// heap.seen update.
void Level::updateFieldOfView(actors::Char& c, BoolArray& fieldOfView) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Level::updateFieldOfView(): Dungeon.level is null");
	}

	// `c instanceof Hero` is c.asHero() != nullptr (-fno-rtti downcast).
	actors::hero::Hero* const hero = c.asHero();
	// Java's `c == Dungeon.hero`. Reference identity on the same object.
	const bool isHero = hero != nullptr && hero == Dungeon::hero.get();

	const int cx = c.pos % width();
	const int cy = c.pos / width();

	// Java: boolean sighted = c.buff(Blindness.class) == null &&
	//     c.buff(Shadows.class) == null && c.isAlive();
	const bool sighted = c.buff(BLINDNESS) == nullptr &&
	                     c.buff(SHADOWS) == nullptr && c.isAlive();
	if (sighted) {
		BoolArray* blocking = nullptr;

		// Java: if (!(Dungeon.level instanceof MiningLevel) ||
		//             Blacksmith.Quest.Type() != Blacksmith.Quest.FUNGI)
		if (std::strcmp(javaClassName(), MINING_LEVEL) != 0 ||
		    actors::mobs::npcs::Blacksmith::Quest::Type() !=
		        actors::mobs::npcs::Blacksmith::Quest::FUNGI) {
			// Java: if ((c instanceof Hero && WARDEN) ||
			//             c instanceof YogFist.SoiledFist ||
			//             c instanceof GnollGeomancer)
			if ((hero != nullptr &&
			     hero->subClass == actors::hero::HeroSubClass::WARDEN) ||
			    std::strcmp(c.javaClassName(), YOG_FIST_SOILED) == 0 ||
			    std::strcmp(c.javaClassName(), GNOLL_GEOMANCER) == 0) {
				// Java: if (blocking == null) {
				//             System.arraycopy(losBlocking, 0,
				//                              modifiableBlocking, 0,
				//                              modifiableBlocking.length);
				//             blocking = modifiableBlocking;
				//         }
				if (blocking == nullptr) {
					modifiableBlocking = Dungeon::level->losBlocking;
					blocking = &modifiableBlocking;
				}
				// Java: for (int i = 0; i < blocking.length; i++)
				//         if (blocking[i] && (map[i] == Terrain.HIGH_GRASS
				//                 || map[i] == Terrain.FURROWED_GRASS))
				//             blocking[i] = false;
				for (size_t i = 0; i < blocking->size(); i++) {
					const int32_t terrain = Dungeon::level->map[i];
					if ((*blocking)[i] != 0 &&
					    (terrain == Terrain::HIGH_GRASS ||
					     terrain == Terrain::FURROWED_GRASS)) {
						(*blocking)[i] = 0;
					}
				}
			}
		}

		// Java: if ((c.alignment != ALLY && !(c instanceof GnollGeomancer))
		//             && Dungeon.level.blobs.containsKey(SmokeScreen.class)
		//             && Dungeon.level.blobs.get(SmokeScreen.class).volume > 0)
		for (const auto& entry : Dungeon::level->blobs) {
			if (std::strcmp(entry.key->name, SMOKE_SCREEN) != 0) continue;
			if (c.alignment == actors::Char::Alignment::ALLY ||
			    std::strcmp(c.javaClassName(), GNOLL_GEOMANCER) == 0) {
				continue;
			}
			const spd::Ref<actors::blobs::Blob>& smoke = entry.value;
			if (smoke == nullptr || smoke->volume <= 0) continue;
			if (blocking == nullptr) {
				modifiableBlocking = Dungeon::level->losBlocking;
				blocking = &modifiableBlocking;
			}
			// Java: for (int i = 0; i < blocking.length; i++)
			//         if (!blocking[i] && s.cur[i] > 0) blocking[i] = true;
			for (size_t i = 0; i < blocking->size(); i++) {
				if ((*blocking)[i] == 0) {
					if (i >= smoke->cur.size()) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"Level::updateFieldOfView(SmokeScreen): "
							"index %d, cur length %d",
							static_cast<int>(i),
							static_cast<int>(smoke->cur.size()));
					}
					if (smoke->cur[i] > 0) {
						(*blocking)[i] = 1;
					}
				}
			}
		}

		if (blocking == nullptr) {
			blocking = &Dungeon::level->losBlocking;
		}

		float viewDist = static_cast<float>(c.viewDistance);
		// Java: if (c instanceof Hero) {
		//           viewDist *= 1f + 0.25f*pointsInTalent(FARSIGHT);
		//           viewDist *= EyeOfNewt.visionRangeMultiplier(); }
		if (hero != nullptr) {
			viewDist *=
				1.0f +
				0.25f *
					static_cast<float>(hero->pointsInTalent(
						actors::hero::Talent::FARSIGHT));
			viewDist *= items::trinkets::EyeOfNewt::visionRangeMultiplier();
		}
		// Java: ShadowCaster.castShadow(cx, cy, width(), fieldOfView,
		//                               blocking, Math.round(viewDist));
		mechanics::ShadowCaster::castShadow(
			cx, cy, width(), fieldOfView, *blocking,
			spd::Math::round(viewDist));
	} else {
		BArray::setFalse(fieldOfView);
	}

	int sense = 1;
	// Java (:1382-1391): currently only the hero can get mind vision.
	if (c.isAlive() && isHero) {
		for (const spd::Ref<actors::buffs::Buff>& b : c.buffs(MIND_VISION)) {
			sense = spd::Math::max(
				static_cast<actors::buffs::MindVision*>(b.get())->distance,
				sense);
		}
		if (c.buff(MAGICAL_SIGHT) != nullptr) {
			sense =
				spd::Math::max(actors::buffs::MagicalSight::DISTANCE, sense);
		}
	}

	// uses rounding
	if (!sighted || sense > 1) {
		if (discoverable.size() != static_cast<size_t>(length())) {
			spd::throwJavaException(
				"NullPointerException",
				"Level::updateFieldOfView(): discoverable is null or stale "
				"(Java NPE'd/AIOOBE'd at Level.java:1396-1413); call "
				"cleanWalls() first");
		}
		const std::vector<int32_t>& rounding =
			mechanics::ShadowCaster::rounding(sense);

		int left, right;
		int pos;
		for (int y = spd::Math::max(0, cy - sense);
		     y <= spd::Math::min(height() - 1, cy + sense); y++) {
			const int dy = spd::Math::abs(cy - y);
			if (rounding[static_cast<size_t>(dy)] < dy) {
				left = cx - rounding[static_cast<size_t>(dy)];
			} else {
				left = sense;
				while (left > 0 &&
				       rounding[static_cast<size_t>(left)] <
				           rounding[static_cast<size_t>(dy)]) {
					left--;
				}
				left = cx - left;
			}
			right = spd::Math::min(width() - 1, cx + cx - left);
			left = spd::Math::max(0, left);
			pos = left + y * width();
			for (int i = 0; i <= right - left; i++) {
				const size_t at = static_cast<size_t>(pos + i);
				if (at >= fieldOfView.size() || at >= discoverable.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"Level::updateFieldOfView(): copy out of range at %d",
						static_cast<int>(at));
				}
				fieldOfView[at] = discoverable[at];
			}
		}
	}

	// Java (:1417-1427): SpiritHawk.HawkAlly reveals nearby mobs when the
	// hero has 3+ EAGLE_EYE points.
	if (std::strcmp(c.javaClassName(), SPIRIT_HAWK_ALLY) == 0 && isHero &&
	    hero->pointsInTalent(actors::hero::Talent::EAGLE_EYE) >= 3) {
		const int range =
			1 + (hero->pointsInTalent(actors::hero::Talent::EAGLE_EYE) - 2);
		for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
			const int p = mob->pos;
			if (!checkedFovGet(fieldOfView, p,
			                   "Level::updateFieldOfView(EAGLE_EYE)") &&
			    distance(c.pos, p) <= range) {
				for (const int32_t i :
				     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
					checkedFovSet(fieldOfView, mob->pos + i,
					              "Level::updateFieldOfView(EAGLE_EYE)");
				}
			}
		}
	}

	// Java (:1430-1527): currently only the hero can get mind vision or
	// awareness.
	if (c.isAlive() && isHero) {
		// Java: if (heroMindFov == null || heroMindFov.length != length())
		//           heroMindFov = new boolean[length()];
		//       else BArray.setFalse(heroMindFov);
		if (heroMindFov.size() != static_cast<size_t>(length())) {
			heroMindFov.assign(static_cast<size_t>(length()), 0);
		} else {
			BArray::setFalse(heroMindFov);
		}

		hero->mindVisionEnemies.clear();

		int mindVisRange = 0;
		if (c.buff(MIND_VISION) != nullptr) {
			mindVisRange = INT32_MAX;  // Integer.MAX_VALUE
		} else {
			if (hero->hasTalent(actors::hero::Talent::HEIGHTENED_SENSES)) {
				mindVisRange =
					1 + hero->pointsInTalent(
					        actors::hero::Talent::HEIGHTENED_SENSES);
			}
			if (c.buff(DIVINE_SENSE_TRACKER) != nullptr) {
				if (hero->heroClass == actors::hero::HeroClass::CLERIC) {
					mindVisRange =
						4 + 4 * hero->pointsInTalent(
						            actors::hero::Talent::DIVINE_SENSE);
				} else {
					mindVisRange =
						1 + 2 * hero->pointsInTalent(
						            actors::hero::Talent::DIVINE_SENSE);
				}
			}
			mindVisRange = spd::Math::max(
				mindVisRange,
				items::trinkets::EyeOfNewt::mindVisionRange());
		}

		if (mindVisRange >= 1) {
			// power of many's life link spell allows allies to get divine
			// sense
			actors::Char* ally =
				actors::hero::abilities::cleric::PowerOfMany::getPoweredAlly();
			if (ally != nullptr &&
			    ally->buff(DIVINE_SENSE_TRACKER) == nullptr) {
				ally = nullptr;
			}

			for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
				// Java: (mob instanceof Mimic && alignment == NEUTRAL &&
				//         ((Mimic) mob).stealthy())
				//     || Char.hasProp(mob, Char.Property.OBJECT)
				const bool stealthyMimic =
					isMimicName(mob->javaClassName()) &&
					mob->alignment == actors::Char::Alignment::NEUTRAL &&
					static_cast<actors::mobs::Mimic*>(mob.get())->stealthy();
				if (stealthyMimic ||
				    actors::Char::hasProp(
				        mob.get(), actors::Char::Property::OBJECT)) {
					continue;
				}
				const int p = mob->pos;
				if (!checkedFovGet(fieldOfView, p,
				                   "Level::updateFieldOfView(mind vision)") &&
				    (distance(c.pos, p) <= mindVisRange ||
				     (ally != nullptr &&
				      distance(ally->pos, p) <= mindVisRange))) {
					for (const int32_t i :
					     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
						checkedFovSet(
							heroMindFov, mob->pos + i,
							"Level::updateFieldOfView(mind vision)");
					}
				}
			}
		}

		if (c.buff(AWARENESS) != nullptr) {
			for (const spd::Ref<items::Heap>& heap : heaps.valueList()) {
				const int p = heap->pos;
				for (const int32_t i :
				     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
					checkedFovSet(heroMindFov, p + i,
					              "Level::updateFieldOfView(Awareness)");
				}
			}
		}

		// Java: for (CharAwareness a : c.buffs(CharAwareness.class)) {
		//           Char ch = (Char) Actor.findById(a.charID);
		//           if (ch == null || !ch.isAlive()
		//                   || Char.hasProp(ch, OBJECT)) continue; ... }
		for (const spd::Ref<actors::buffs::Buff>& b :
		     c.buffs(TALISMAN_CHAR_AWARENESS)) {
			auto* const a = static_cast<
				items::artifacts::TalismanOfForesight::CharAwareness*>(
				b.get());
			actors::Char* ch = nullptr;
			const spd::Ref<actors::Actor> found =
				actors::Actor::findById(a->charID);
			if (found != nullptr) {
				// Java's blind `(Char)` cast: a non-Char actor is a
				// ClassCastException there.
				ch = found->asChar();
				if (ch == nullptr) {
					spd::throwJavaException(
						"ClassCastException",
						"Level::updateFieldOfView: actor id %d is not a "
						"Char (Java's (Char) cast would throw)",
						a->charID);
				}
			}
			if (ch == nullptr || !ch->isAlive() ||
			    actors::Char::hasProp(ch, actors::Char::Property::OBJECT)) {
				continue;
			}
			const int p = ch->pos;
			for (const int32_t i :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
				checkedFovSet(heroMindFov, p + i,
				              "Level::updateFieldOfView(CharAwareness)");
			}
		}

		for (const spd::Ref<actors::buffs::Buff>& b :
		     c.buffs(TALISMAN_HEAP_AWARENESS)) {
			auto* const h = static_cast<
				items::artifacts::TalismanOfForesight::HeapAwareness*>(
				b.get());
			if (Dungeon::depth != h->depth || Dungeon::branch != h->branch) {
				continue;
			}
			for (const int32_t i :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
				checkedFovSet(heroMindFov, h->pos + i,
				              "Level::updateFieldOfView(HeapAwareness)");
			}
		}

		// Java: for (Mob m : mobs) { if (m instanceof Ward
		//           || m instanceof Lotus || m instanceof HawkAlly
		//           || m.buff(PowerBuff.class) != null) { ... } }
		for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
			const char* const name = m->javaClassName();
			if (!isWardName(name) && !isLotusName(name) &&
			    std::strcmp(name, SPIRIT_HAWK_ALLY) != 0 &&
			    m->buff(POWER_BUFF) == nullptr) {
				continue;
			}
			if (m->fieldOfView.size() != static_cast<size_t>(length())) {
				m->fieldOfView.assign(static_cast<size_t>(length()), 0);
				Dungeon::level->updateFieldOfView(*m, m->fieldOfView);
			}
			heroMindFov = BArray::or_(heroMindFov, m->fieldOfView,
			                          heroMindFov);
		}

		for (const spd::Ref<actors::buffs::Buff>& b :
		     c.buffs(REVEALED_AREA)) {
			auto* const a = static_cast<actors::buffs::RevealedArea*>(b.get());
			if (Dungeon::depth != a->depth || Dungeon::branch != a->branch) {
				continue;
			}
			for (const int32_t i :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
				checkedFovSet(heroMindFov, a->pos + i,
				              "Level::updateFieldOfView(RevealedArea)");
			}
		}

		// set mind vision chars
		for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
			if (checkedFovGet(heroMindFov, mob->pos,
			                  "Level::updateFieldOfView(mindVisionEnemies)") &&
			    !checkedFovGet(fieldOfView, mob->pos,
			                   "Level::updateFieldOfView(mindVisionEnemies)")) {
				hero->mindVisionEnemies.add(mob);
			}
		}

		// Java: BArray.or(heroMindFov, fieldOfView, fieldOfView);
		fieldOfView = BArray::or_(heroMindFov, fieldOfView, fieldOfView);
	}

	// Java (:1529-1533): mark heaps inside the hero's FOV as seen.
	if (isHero) {
		for (const spd::Ref<items::Heap>& heap : heaps.valueList()) {
			if (!heap->seen &&
			    checkedFovGet(fieldOfView, heap->pos,
			                  "Level::updateFieldOfView(heap.seen)")) {
				heap->seen = true;
			}
		}
	}
}

// Java: public float levelExplorePercent(int depth) (:1537-1539) -- 0.
float Level::levelExplorePercent(int depth) {
	(void)depth;
	return 0.0f;
}

// ---------------------------------------------------------------------------
// Geometry (:1541-1584)
// ---------------------------------------------------------------------------

// Java: public int distance(int a, int b) (:1541-1547)
int Level::distance(int a, int b) const {
	const int ax = javaRem(a, width_);
	const int ay = javaDiv(a, width_);
	const int bx = javaRem(b, width_);
	const int by = javaDiv(b, width_);
	return spd::Math::max(spd::Math::abs(wrapSub(ax, bx)),
	                      spd::Math::abs(wrapSub(ay, by)));
}

// Java: public boolean adjacent(int a, int b) (:1549-1551)
bool Level::adjacent(int a, int b) const {
	return distance(a, b) == 1;
}

// Java: public float trueDistance(int a, int b) (:1553-1560) -- Pythagorean,
// as if there were no movement grid.
float Level::trueDistance(int a, int b) const {
	const int ax = javaRem(a, width_);
	const int ay = javaDiv(a, width_);
	const int bx = javaRem(b, width_);
	const int by = javaDiv(b, width_);
	const double dx = static_cast<double>(spd::Math::abs(wrapSub(ax, bx)));
	const double dy = static_cast<double>(spd::Math::abs(wrapSub(ay, by)));
	return static_cast<float>(
		spd::Math::sqrt(spd::Math::pow(dx, 2.0) + spd::Math::pow(dy, 2.0)));
}

// Java: public boolean invalidHeroPos(int tile) (:1562-1568) -- only checks
// the base terrain; temporary blob changes (e.g. light wall) are ignored.
bool Level::invalidHeroPos(int tile) const {
	if (tile < 0 || tile >= length_) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Level::invalidHeroPos(%d): length %d", tile,
		                        length_);
	}
	const int32_t flags = terrainFlags(map[static_cast<size_t>(tile)]);
	// not passable and not avoid
	return (flags & Terrain::PASSABLE) == 0 && (flags & Terrain::AVOID) == 0;
}

// Java: public boolean insideMap(int tile) (:1570-1576) -- top and bottom row
// and beyond, left and right column.
bool Level::insideMap(int tile) const {
	if (width_ == 0) {
		// Java: `tile % width` throws ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "Level::insideMap(): width is 0");
	}
	return !((tile < width_ || tile >= length_ - width_) ||
	         (javaRem(tile, width_) == 0 || javaRem(tile, width_) == width_ - 1));
}

// Java: public Point cellToPoint(int cell) (:1578-1580)
Point Level::cellToPoint(int cell) const {
	return Point(javaRem(cell, width_), javaDiv(cell, width_));
}

// Java: public int pointToCell(Point p) (:1582-1584)
int Level::pointToCell(const Point& p) const {
	return wrapAdd(wrapMul(p.y, width_), p.x);
}

// ---------------------------------------------------------------------------
// Descriptive names (:1586-1690). The keys -- including Java's "entrace_name"
// typo -- are copied verbatim; they are message-bundle keys, not code.
// ---------------------------------------------------------------------------

// Java: public String tileName(int tile) (:1586-1649)
spd::String Level::tileName(int tile) {
	switch (tile) {
	case Terrain::CHASM:
		return levelMessage("chasm_name");
	case Terrain::EMPTY:
	case Terrain::EMPTY_SP:
	case Terrain::EMPTY_DECO:
	case Terrain::CUSTOM_DECO_EMPTY:
	case Terrain::SECRET_TRAP:
		return levelMessage("floor_name");
	case Terrain::GRASS:
		return levelMessage("grass_name");
	case Terrain::WATER:
		return levelMessage("water_name");
	case Terrain::WALL:
	case Terrain::WALL_DECO:
	case Terrain::SECRET_DOOR:
		return levelMessage("wall_name");
	case Terrain::DOOR:
		return levelMessage("closed_door_name");
	case Terrain::OPEN_DOOR:
		return levelMessage("open_door_name");
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return levelMessage("entrace_name");  // Java's typo
	case Terrain::EXIT:
		return levelMessage("exit_name");
	case Terrain::EMBERS:
		return levelMessage("embers_name");
	case Terrain::FURROWED_GRASS:
		return levelMessage("furrowed_grass_name");
	case Terrain::LOCKED_DOOR:
	case Terrain::HERO_LKD_DR:
		return levelMessage("locked_door_name");
	case Terrain::CRYSTAL_DOOR:
		return levelMessage("crystal_door_name");
	case Terrain::PEDESTAL:
		return levelMessage("pedestal_name");
	case Terrain::BARRICADE:
		return levelMessage("barricade_name");
	case Terrain::HIGH_GRASS:
		return levelMessage("high_grass_name");
	case Terrain::LOCKED_EXIT:
		return levelMessage("locked_exit_name");
	case Terrain::UNLOCKED_EXIT:
		return levelMessage("unlocked_exit_name");
	case Terrain::WELL:
		return levelMessage("well_name");
	case Terrain::EMPTY_WELL:
		return levelMessage("empty_well_name");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return levelMessage("statue_name");
	case Terrain::INACTIVE_TRAP:
		return levelMessage("inactive_trap_name");
	case Terrain::BOOKSHELF:
		return levelMessage("bookshelf_name");
	case Terrain::ALCHEMY:
		return levelMessage("alchemy_name");
	default:
		return levelMessage("default_name");
	}
}

// Java: public String tileDesc(int tile) (:1651-1690)
spd::String Level::tileDesc(int tile) {
	switch (tile) {
	case Terrain::CHASM:
		return levelMessage("chasm_desc");
	case Terrain::WATER:
		return levelMessage("water_desc");
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return levelMessage("entrance_desc");
	case Terrain::EXIT:
	case Terrain::UNLOCKED_EXIT:
		return levelMessage("exit_desc");
	case Terrain::EMBERS:
		return levelMessage("embers_desc");
	case Terrain::HIGH_GRASS:
	case Terrain::FURROWED_GRASS:
		return levelMessage("high_grass_desc");
	case Terrain::LOCKED_DOOR:
	case Terrain::HERO_LKD_DR:
		return levelMessage("locked_door_desc");
	case Terrain::CRYSTAL_DOOR:
		return levelMessage("crystal_door_desc");
	case Terrain::LOCKED_EXIT:
		return levelMessage("locked_exit_desc");
	case Terrain::BARRICADE:
		return levelMessage("barricade_desc");
	case Terrain::INACTIVE_TRAP:
		return levelMessage("inactive_trap_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return levelMessage("statue_desc");
	case Terrain::ALCHEMY:
		return levelMessage("alchemy_desc");
	case Terrain::EMPTY_WELL:
		return levelMessage("empty_well_desc");
	default:
		return spd::String("");
	}
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
