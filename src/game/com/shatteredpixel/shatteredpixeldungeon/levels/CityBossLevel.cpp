// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel (SPN v4.0.3).
// See CityBossLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityBossLevel.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DwarfKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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

using painters::Painter;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

namespace {

// ---------------------------------------------------------------------------
// Dotted Java class names (the -fno-rtti class identity).
// ---------------------------------------------------------------------------

const char* const kDwarfKing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";
const char* const kSummoning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$Summoning";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// ---------------------------------------------------------------------------
// Save keys, Java's spelling verbatim (:116).
// ---------------------------------------------------------------------------

const char* const IMP_SHOP = "imp_shop";

// ---------------------------------------------------------------------------
// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// LockedFloor is only named through a template / dotted string in this file,
// so without a real reference its .cpp.obj (and its SPD_REGISTER_CLASS
// initialiser) would be dropped from a static link. The lambda is never
// invoked; the volatile read at the use site keeps it from being discarded.
// ---------------------------------------------------------------------------

spd::Ref<actors::buffs::LockedFloor> (*volatile const kLinkLockedFloor)() = []() {
	return spd::makeRef<actors::buffs::LockedFloor>();
};

// ---------------------------------------------------------------------------
// Loud refusal for a dependency that has no port yet (same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state).
// ---------------------------------------------------------------------------

[[noreturn]] void unportedMethod(const char* method,
                                const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java indexes int[]/boolean[] fields directly, which AIOOBEs on a stale
// value. The port refuses loudly with the same Java exception instead of
// reading out of bounds.
int32_t mapValue(const Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "CityBossLevel: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int i) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "CityBossLevel: boolean index %d, length %d",
		                        i, static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// ---------------------------------------------------------------------------
// The three fixed rects of the level (:69-71). Java keeps them as static
// finals; functions keep them from being initialised before the geometry
// constants below (no static-initialisation-order surprises).
// ---------------------------------------------------------------------------

const Rect& entryRect() {
	static const Rect rect(1, 37, 14, 48);
	return rect;
}

const Rect& arenaRect() {
	static const Rect rect(CityBossLevel::ARENA_LEFT, CityBossLevel::ARENA_TOP,
	                       CityBossLevel::ARENA_RIGHT,
	                       CityBossLevel::ARENA_BOTTOM);
	return rect;
}

const Rect& endRect() {
	static const Rect rect(0, 0, 15, 22);
	return rect;
}

// Java's static block (:79-86) reads arena.center(). Rect.center() draws a
// Random.Int(2) per EVEN span; this arena is 13x13, so both spans are odd and
// no draw happens -- the centre is plain integer arithmetic and the whole
// geometry is a compile-time constant.
constexpr int kArenaCenterX =
	(CityBossLevel::ARENA_LEFT + CityBossLevel::ARENA_RIGHT) / 2;
constexpr int kArenaCenterY =
	(CityBossLevel::ARENA_TOP + CityBossLevel::ARENA_BOTTOM) / 2;

// Messages.get(CityLevel.class, key): the class chain Java would walk on a
// miss (CityLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* cityLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kCityLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel",
		&kRegularLevelClass};
	return &kCityLevelClass;
}

}  // namespace

// Java: public static final int throne; (:76), from the static block (:79-86):
//   Point c = arena.center(); throne = c.x + c.y * WIDTH;
const int CityBossLevel::throne =
	kArenaCenterX + kArenaCenterY * CityBossLevel::WIDTH;

// Java: private static final int[] pedestals; (:77), same block, in Java's
// order: (cx-3,cy-3), (cx+3,cy-3), (cx+3,cy+3), (cx-3,cy+3).
const int CityBossLevel::pedestals[4] = {
	(kArenaCenterX - 3) + (kArenaCenterY - 3) * CityBossLevel::WIDTH,
	(kArenaCenterX + 3) + (kArenaCenterY - 3) * CityBossLevel::WIDTH,
	(kArenaCenterX + 3) + (kArenaCenterY + 3) * CityBossLevel::WIDTH,
	(kArenaCenterX - 3) + (kArenaCenterY + 3) * CityBossLevel::WIDTH,
};

// Java: the instance initializer (:61-64)
CityBossLevel::CityBossLevel() {
	color1 = 0x4b6636;
	color2 = 0xf2f2f2;
}

const char* CityBossLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel";
}

// Java: @Override public void playLevelMusic() (:90-104)
void CityBossLevel::playLevelMusic() {
	// unported: Music, Assets (CITY_BOSS/CITY_BOSS_FINALE and
	// CityLevel.CITY_TRACK_LIST/CITY_TRACK_CHANCES) and BossHealthBar's
	// bleeding state. There is no audio layer in the port;
	// Level::playLevelMusic() is a no-op too.
}

// Java: @Override public String tilesTex() (:106-109)
const char* CityBossLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_CITY. nullptr is the base class's
	// safe value (Level::tilesTex()).
	return nullptr;
}

// Java: @Override public String waterTex() (:111-114)
const char* CityBossLevel::waterTex() const {
	// unported: Assets.Environment.WATER_CITY.
	return nullptr;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:118-122)
void CityBossLevel::storeInBundle(spd::Bundle& bundle) const {
	Level::storeInBundle(bundle);
	// Java: bundle.put(IMP_SHOP, impShop) -- a null ImpShopRoom writes
	// nothing, exactly like putBundlable with a null pointer.
	bundle.putBundlable(IMP_SHOP, impShop.get());
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:124-131)
void CityBossLevel::restoreFromBundle(spd::Bundle& bundle) {
	Level::restoreFromBundle(bundle);

	// Java: impShop = (ImpShopRoom) bundle.get(IMP_SHOP);
	// ImpShopRoom is unported; the ported ShopRoom base is the stand-in the
	// build writes. A real ImpShopRoom save would already have aborted in the
	// registry (its generated entry is an unported-class stub).
	impShop = nullptr;
	spd::Bundlable* const raw = bundle.get(IMP_SHOP);
	if (raw != nullptr) {
		if (std::strcmp(raw->javaClassName(),
		                rooms::special::ShopRoom::JAVA_CLASS_NAME) != 0) {
			spd::throwJavaException(
				"ClassCastException",
				"CityBossLevel::restoreFromBundle: imp_shop is %s, not an "
				"ImpShopRoom (unported); the build writes the ShopRoom "
				"stand-in",
				raw->javaClassName());
		}
		impShop = spd::Ref<rooms::special::ShopRoom>(
			static_cast<rooms::special::ShopRoom*>(raw));
	}

	// Java: if (map[topDoor] != Terrain.LOCKED_DOOR && Imp.Quest.earnedShop()
	//           && !impShop.shopSpawned()) spawnShop();
	// Imp and ImpShopRoom are unported: there is no quest state in this build
	// and no shop stock to spawn, so only the map guard is evaluated (a locked
	// level is left untouched, and an unlocked one is the documented no-op).
	if (mapValue(*this, topDoor) != Terrain::LOCKED_DOOR) {
		if (impShop == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CityBossLevel::restoreFromBundle(): imp_shop is null and the "
				"top door is unlocked (Java: impShop.shopSpawned())");
		}
	}
}

// Java: @Override protected boolean build() (:134-230)
bool CityBossLevel::build() {
	setSize(WIDTH, HEIGHT);

	const Rect& entry = entryRect();

	// entrance room
	Painter::fill(*this, entry, Terrain::WALL);
	Painter::fill(*this, entry, 1, Terrain::BOOKSHELF);
	Painter::fill(*this, entry, 2, Terrain::EMPTY);

	Painter::fill(*this, entry.left + 3, entry.top + 3, 1, 5,
	              Terrain::BOOKSHELF);
	Painter::fill(*this, entry.right - 4, entry.top + 3, 1, 5,
	              Terrain::BOOKSHELF);

	Painter::set(*this, entry.left + 5, entry.top + 1, Terrain::REGION_DECO);
	Painter::set(*this, entry.left + 7, entry.top + 1, Terrain::REGION_DECO);

	Point c = entry.center();

	Painter::fill(*this, c.x - 1, c.y - 2, 3, 1, Terrain::STATUE);
	Painter::fill(*this, c.x - 1, c.y, 3, 1, Terrain::STATUE);
	Painter::fill(*this, c.x - 1, c.y + 2, 3, 1, Terrain::STATUE);
	Painter::fill(*this, c.x, entry.top + 1, 1, 6, Terrain::CUSTOM_DECO_EMPTY);

	Painter::set(*this, c.x, entry.top, Terrain::DOOR);

	// NAME DEVIATION: Java's local is named `entrance`, which would shadow the
	// entrance() method in C++.
	const int entranceCell = c.x + (c.y + 2) * width();
	Painter::set(*this, entranceCell, Terrain::ENTRANCE);
	transitions.add(spd::makeRef<features::LevelTransition>(
		*this, entranceCell,
		features::LevelTransition::Type::REGULAR_ENTRANCE));

	// DK's throne room
	const Rect& arena = arenaRect();

	Painter::fillDiamond(*this, arena, 1, Terrain::EMPTY);

	Painter::fill(*this, arena, 5, Terrain::CUSTOM_DECO_EMPTY);
	Painter::fill(*this, arena, 6, Terrain::CUSTOM_DECO);

	// A fresh const instead of `c = arena.center()`: Point's user-declared copy
	// constructor makes the implicit copy assignment deprecated.
	const Point arenaCenter = arena.center();
	Painter::set(*this, arenaCenter.x - 3, arenaCenter.y, Terrain::STATUE);
	Painter::set(*this, arenaCenter.x - 4, arenaCenter.y, Terrain::STATUE);
	Painter::set(*this, arenaCenter.x + 3, arenaCenter.y, Terrain::STATUE);
	Painter::set(*this, arenaCenter.x + 4, arenaCenter.y, Terrain::STATUE);

	Painter::set(*this, pedestals[0], Terrain::PEDESTAL);
	Painter::set(*this, pedestals[1], Terrain::PEDESTAL);
	Painter::set(*this, pedestals[2], Terrain::PEDESTAL);
	Painter::set(*this, pedestals[3], Terrain::PEDESTAL);

	Painter::fill(*this, arenaCenter.x, arenaCenter.y + 2, 1, 4,
	              Terrain::CUSTOM_DECO_EMPTY);

	Painter::set(*this, arenaCenter.x, arena.top, Terrain::LOCKED_DOOR);

	// exit hallway
	const Rect& end = endRect();

	Painter::fill(*this, end, Terrain::CHASM);
	Painter::fill(*this, end.left + 4, end.top + 5, 7, 18, Terrain::EMPTY);
	Painter::fill(*this, end.left + 4, end.top + 5, 7, 4, Terrain::EXIT);

	// NAME DEVIATION: Java's local is named `exit`, which would shadow the
	// exit() method in C++.
	const int exitCell = end.left + 7 + (end.top + 8) * width();
	const spd::Ref<features::LevelTransition> exitTransition =
		spd::makeRef<features::LevelTransition>(
			*this, exitCell,
			features::LevelTransition::Type::REGULAR_EXIT);
	exitTransition->set(end.left + 4, end.top + 4, end.left + 4 + 6,
	                    end.top + 4 + 4);
	transitions.add(exitTransition);

	// Java: impShop = new ImpShopRoom(); ImpShopRoom is unported, so the
	// ported ShopRoom base stands in for its geometry (rect, center(), save
	// fields). Its paint() only generates the shop stock and changes no tile.
	impShop = spd::makeRef<rooms::special::ShopRoom>();
	impShop->set(end.left + 3, end.top + 12, end.left + 11, end.top + 20);
	Painter::set(*this, impShop->center(), Terrain::PEDESTAL);

	Painter::set(*this, impShop->left + 2, impShop->top, Terrain::STATUE);
	Painter::set(*this, impShop->left + 6, impShop->top, Terrain::STATUE);

	Painter::fill(*this, end.left + 5, end.bottom + 1, 5, 1, Terrain::EMPTY);
	Painter::fill(*this, end.left + 6, end.bottom + 2, 3, 1, Terrain::EMPTY);

	// Java: impShop.paint(this) -- ImpShopRoom.paint() only fills
	// itemsToSpawn via generateItems(); no tile is written. Both the room class
	// and most of its stock are unported, so the call is skipped (spawnShop()
	// documents the same guard). Consequence: the stock's RNG draws are absent,
	// so CityPainter below sees a different generator state than Java would for
	// the same seed. The geometry checks do not depend on the seed.
	{
		spd::Ref<painters::CityPainter> cityPainter =
			spd::makeRef<painters::CityPainter>();
		// Java: new CityPainter().paint(this, null) -- the single-argument
		// overload is the port's spelling of the null room list.
		cityPainter->paint(*this);
	}

	// pillars last, no deco on these
	Painter::fill(*this, end.left + 1, end.top + 2, 2, 2, Terrain::WALL);
	Painter::fill(*this, end.left + 1, end.top + 7, 2, 2, Terrain::WALL);
	Painter::fill(*this, end.left + 1, end.top + 12, 2, 2, Terrain::WALL);
	Painter::fill(*this, end.left + 1, end.top + 17, 2, 2, Terrain::WALL);

	Painter::fill(*this, end.right - 3, end.top + 2, 2, 2, Terrain::WALL);
	Painter::fill(*this, end.right - 3, end.top + 7, 2, 2, Terrain::WALL);
	Painter::fill(*this, end.right - 3, end.top + 12, 2, 2, Terrain::WALL);
	Painter::fill(*this, end.right - 3, end.top + 17, 2, 2, Terrain::WALL);

	// unported: the three nested CustomTilemap visuals
	// (CustomGroundVisuals/CustomTerrainVisuals/CustomWallVisuals, :455-832).
	// CustomTilemap is not ported and Level has no visuals Group.

	return true;
}

// Java: public int getSummoningPos() (:232-254) -- a random pedestal that
// doesn't already have a summon inbound on it, or -1.
int CityBossLevel::getSummoningPos() {
	const spd::Ref<actors::mobs::Mob> king = getKing();
	if (king == nullptr) {
		// Java dereferences king here (NPE) -- there is always a king in the
		// real encounter.
		spd::throwJavaException(
			"NullPointerException",
			"CityBossLevel::getSummoningPos(): no DwarfKing on the level "
			"(Java: king.buffs)");
	}

	std::vector<int32_t> positions;
	for (const int pedestal : pedestals) {
		bool clear = true;
		for (const spd::Ref<actors::buffs::Buff>& b :
		     king->buffs(kSummoning)) {
			const actors::mobs::DwarfKing::Summoning* const summoning =
				static_cast<actors::mobs::DwarfKing::Summoning*>(b.get());
			if (summoning->getPos() == pedestal) {
				clear = false;
				break;
			}
		}
		if (clear) {
			positions.push_back(pedestal);
		}
	}
	if (positions.empty()) {
		return -1;
	}
	return *Random::element(positions);
}

// Java: private Mob getKing() (:256-261)
spd::Ref<actors::mobs::Mob> CityBossLevel::getKing() {
	for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
		if (std::strcmp(m->javaClassName(), kDwarfKing) == 0) return m;
	}
	return nullptr;
}

// Java: @Override protected void createMobs() (:263-265) -- empty: the king
// is created by seal(), not by the level-generation pass.
void CityBossLevel::createMobs() {}

// Java: public Actor addRespawner() (:267-269) -- null.
// C++ SHADOW of Level::addRespawner() (non-virtual).
spd::Ref<actors::Actor> CityBossLevel::addRespawner() {
	return nullptr;
}

// Java: @Override protected void createItems() (:271-285)
void CityBossLevel::createItems() {
	Random::pushGenerator(Random::Long());
	// unported: Bones.get() and the bones-item drop loop (Bones, Heap item
	// placement and Item sprites). With no bones Java's loop body is skipped;
	// the generator push/pop is the representable part and keeps the RNG
	// stream exact for the null-bones case.
	Random::popGenerator();
}

// Java: @Override public int randomRespawnCell(Char ch) (:287-304)
int CityBossLevel::randomRespawnCell(actors::Char* ch) {
	std::vector<int32_t> candidates;
	for (const int32_t i : spd::game::com::watabou::utils::PathFinder::
	         NEIGHBOURS8) {
		const int cell = entrance() + i;
		if (cell < 0 || static_cast<size_t>(cell) >= passable.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"CityBossLevel::randomRespawnCell(): cell %d, level %d", cell,
				length());
		}
		if (passable[static_cast<size_t>(cell)] != 0 &&
		    actors::Actor::findChar(cell) == nullptr &&
		    (!actors::Char::hasProp(ch, actors::Char::Property::LARGE) ||
		     openSpace[static_cast<size_t>(cell)] != 0)) {
			candidates.push_back(cell);
		}
	}

	if (candidates.empty()) {
		return -1;
	}
	return *Random::element(candidates);
}

// Java: @Override public boolean invalidHeroPos(int tile) (:306-313) -- the
// hero cannot be above the top door while it is locked.
// C++ SHADOW of Level::invalidHeroPos() (non-virtual).
bool CityBossLevel::invalidHeroPos(int tile) const {
	if (mapValue(*this, topDoor) == Terrain::LOCKED_DOOR && tile <= topDoor) {
		return true;
	}
	return Level::invalidHeroPos(tile);
}

// Java: @Override public void occupyCell(Char ch) (:315-323)
// C++ SHADOW of Level::occupyCell() (non-virtual).
void CityBossLevel::occupyCell(actors::Char& ch) {
	if (mapValue(*this, bottomDoor) != Terrain::LOCKED_DOOR &&
	    mapValue(*this, topDoor) == Terrain::LOCKED_DOOR &&
	    ch.pos < bottomDoor && &ch == Dungeon::heroChar()) {
		seal();
	}

	Level::occupyCell(ch);
}

// Java: @Override public void seal() (:325-365)
// C++ SHADOW of Level::seal() (non-virtual).
void CityBossLevel::seal() {
	actors::Char* const hero = Dungeon::heroChar();

	// Java: super.seal() -- Level.java:651-656:
	//   if (!locked) { locked = true; Buff.affect(Dungeon.hero, LockedFloor); }
	// Level's port refuses because Level cannot reach the hero; here
	// Dungeon::heroChar() and the ported LockedFloor make the body
	// expressible, so it is reproduced instead of aborting.
	if (!locked) {
		locked = true;
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CityBossLevel::seal(): Dungeon.hero is null "
				"(Level.seal: Buff.affect would NPE)");
		}
		const spd::Ref<actors::Char> heroRef = hero->shared_from_this();
		(void)kLinkLockedFloor;
		actors::buffs::Buff::affect<actors::buffs::LockedFloor>(heroRef,
		                                                        kLockedFloor);
	}

	Statistics::qualifiedForBossChallengeBadge = true;

	// moves intelligent allies with the hero, preferring closer pos to
	// entrance door
	const Rect& arena = arenaRect();
	const int doorPos =
		pointToCell(Point(arena.left + arena.width() / 2, arena.bottom));
	actors::mobs::Mob::holdAllies(*this, doorPos);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CityBossLevel::seal(): Dungeon.hero is null "
			"(Java: Dungeon.hero.pos)");
	}
	actors::mobs::Mob::restoreAllies(*this, hero->pos, doorPos);

	const spd::Ref<actors::mobs::DwarfKing> boss =
		spd::makeRef<actors::mobs::DwarfKing>();
	boss->state = boss->WANDERING;
	boss->pos = pointToCell(arena.center());
	// Java: GameScene.add(boss) -- the gameplay half (the scene's sprite add
	// is VFX).
	mobs.add(boss);
	actors::Actor::add(boss);
	boss->beckon(hero->pos);

	if (boolAt(heroFOV, boss->pos)) {
		boss->notice();
		// unported: boss.sprite.alpha(0) and the AlphaTweener -- VFX.
	}

	// The DwarfKing port reads the throne/pedestals through its documented
	// arena seam (DwarfKing.h) because it cannot name this class. The level
	// owns the geometry, so the fight installs it here; the unit test clears
	// it again.
	actors::mobs::DwarfKing::setBossArenaForTest(
		throne, std::vector<int32_t>(pedestals, pedestals + 4));

	Level::set(bottomDoor, Terrain::LOCKED_DOOR);
	// Java: GameScene.updateMap(bottomDoor) -- rendering only.
	Dungeon::observe();

	const spd::Ref<items::Heap> h = heaps.get(bottomDoor);
	if (h != nullptr) {
		unportedMethod(
			"CityBossLevel::seal()",
			"Heap item relocation, Level::drop and Item sprites "
			"(CityBossLevel.java:351-357)");
	}

	// Java: Game.runOnRenderThread(() -> Music.INSTANCE.play(...)) -- there is
	// no audio layer in the port.
}

// Java: @Override public void unseal() (:367-393)
// C++ SHADOW of Level::unseal() (non-virtual).
void CityBossLevel::unseal() {
	// Java: super.unseal() -- Level.java:658-665:
	//   if (locked) { locked = false;
	//                 if (Dungeon.hero.buff(LockedFloor) != null) detach(); }
	// Same rationale as seal(): the base port stub is replaced by the exact
	// Java body here.
	if (locked) {
		locked = false;
		actors::Char* const hero = Dungeon::heroChar();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CityBossLevel::unseal(): Dungeon.hero is null "
				"(Java: Dungeon.hero.buff)");
		}
		const spd::Ref<actors::buffs::Buff> lockedFloor =
			hero->buff(kLockedFloor);
		if (lockedFloor != nullptr) {
			lockedFloor->detach();
		}
	}

	Level::set(bottomDoor, Terrain::DOOR);
	// Java: GameScene.updateMap(bottomDoor) -- rendering only.

	Level::set(topDoor, Terrain::DOOR);
	// Java: GameScene.updateMap(topDoor) -- rendering only.

	// Java: if (Imp.Quest.earnedShop()) spawnShop();
	// Imp and ImpShopRoom are unported: no quest state exists in this build
	// and the shop stock cannot be spawned. Documented no-op (the same guard
	// as build()'s impShop.paint()).
	Dungeon::observe();

	// Java: Game.runOnRenderThread(... Music fadeOut/end) -- no audio layer.
}

// Java: @Override public String tileName(int tile) (:402-415)
spd::String CityBossLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(cityLevelMessageClass(), "water_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:417-439)
spd::String CityBossLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "entrance_desc");
	case Terrain::EXIT:
		return messages::Messages::get(cityLevelMessageClass(), "exit_desc");
	case Terrain::WALL_DECO:
	case Terrain::EMPTY_DECO:
		return messages::Messages::get(cityLevelMessageClass(), "deco_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "statue_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals()/addWallVisuals() (:441-453) and the nested CustomTilemap
// visuals (:455-832) are not ported: CustomTilemap needs the noosa tilemap
// layer and Level has no `visuals` Group yet (Level.h lists it as unported).

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel",
	CityBossLevel);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
