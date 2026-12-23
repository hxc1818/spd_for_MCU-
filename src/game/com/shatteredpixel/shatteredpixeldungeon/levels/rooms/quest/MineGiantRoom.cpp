// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineGiantRoom
// (SPN v4.0.3), implementation. MineGiantRoom.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineGiantRoom.h"

#include <cmath>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGeomancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;
using spd::game::com::watabou::utils::Rect;

namespace {

const char* const kMineGiantRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineGiantRoom";
const char* const kCrystalSpireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire";
const char* const kFungalCoreName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalCore";
const char* const kGnollGeomancerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer";
const char* const kRockArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"RockArmor";

// Static-archive linkage: RockArmor is reached only through Buff::affect's
// template and its dotted name, so an explicit thunk keeps its TU (and
// SPD_REGISTER_CLASS initialiser) linked in.
spd::Ref<actors::mobs::GnollGeomancer::RockArmor> (*volatile const
	kLinkRockArmor)() = []() {
	return spd::makeRef<actors::mobs::GnollGeomancer::RockArmor>();
};

// Java: `new CrystalSpire()` / `new FungalCore()` etc. The concrete mob class
// may not be ported yet, so it is resolved through the runtime registry (the
// Firebloom.cpp idiom). A missing entry is a documented refusal; the blind
// Bundlable-to-Mob cast is the registry's established contract
// (DistortionTrap.cpp).
spd::Ref<actors::mobs::Mob> newMobFromRegistry(const char* javaName,
                                              const char* where) {
	const spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: %s is not ported yet (no C++ class registered)", where,
			javaName);
	}
	if (cls->factory == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the registry entry for %s has no factory", where, javaName);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the factory for %s returned null", where, javaName);
	}
	return spd::Ref<actors::mobs::Mob>(
		static_cast<actors::mobs::Mob*>(raw));
}

}  // namespace

MineGiantRoom::MineGiantRoom() : MineCaveRoom() {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() (:45-48)
std::array<float, 3> MineGiantRoom::sizeCatProbs() const {
	return {0.0f, 0.0f, 1.0f};
}

// Java: @Override protected float fill() (:50-52)
float MineGiantRoom::fill() const {
	return 0.70f;
}

// Java: @Override public int mobSpawnWeight() (:55-59) -- C++ SHADOW, see the
// header note.
int MineGiantRoom::mobSpawnWeight() const {
	return 1;
}

// Java: @Override public void paint(Level level) (:62-147)
void MineGiantRoom::paint(Level& level) {
	paintCaveBase(level);

	const MineQuest::Type questType = MineQuest::type();
	if (questType == MineQuest::Type::CRYSTAL) {
		Painter::fillEllipse(level, *this, 3, Terrain::EMPTY);

		for (int i = 0; i < width() * height() / 2; i++) {
			const Point r = random(1);
			if (level.map[static_cast<size_t>(level.pointToCell(r))] !=
			    Terrain::WALL) {
				Painter::set(level, r, Terrain::MINE_CRYSTAL);
			}
		}

		const Point p = center();
		const spd::Ref<actors::mobs::Mob> m =
			newMobFromRegistry(kCrystalSpireName, "MineGiantRoom::paint");
		m->pos = level.pointToCell(p);
		level.mobs.add(m);
		Painter::set(level, p, Terrain::EMPTY);
	} else if (questType == MineQuest::Type::GNOLL) {
		Painter::fillEllipse(level, *this, 3, Terrain::EMPTY);

		// connections to non-secret rooms have a 9/10 chance to become empty,
		// otherwise wall
		sealMineDoors();

		const spd::ArrayList<spd::Ref<Room::Door>> doors = wallDoors();

		for (const Point& p : getPoints()) {
			const int cell = level.pointToCell(p);
			if (level.map[static_cast<size_t>(cell)] == Terrain::EMPTY) {
				float dist = 1000;
				for (const spd::Ref<Room::Door>& d : doors) {
					dist = spd::Math::min(dist, Point::distance(p, *d));
				}
				dist = spd::game::com::watabou::utils::GameMath::gate(
					1.0f, dist - 0.5f, 3.1f);
				const float val = Random::Float(static_cast<float>(
					std::pow(static_cast<double>(dist), 2)));
				if (val <= 0.75f || dist <= 1) {
					Painter::set(level, cell, Terrain::MINE_BOULDER);
				} else if (val <= 5.0f && dist <= 3) {
					Painter::set(level, cell, Terrain::EMPTY_DECO);
				}
			}
		}

		// Java: Point center = center(); -- the local shadows the method, so
		// the port names it roomCenter.
		const Point roomCenter = center();
		const Rect centerArea(roomCenter.x - 2, roomCenter.y - 2,
		                      roomCenter.x + 3, roomCenter.y + 3);
		Painter::fillEllipse(level, centerArea, 0, Terrain::MINE_BOULDER);
		Painter::fill(level, centerArea, 2, Terrain::EMPTY_DECO);

		// Java: GnollGeomancer g = new GnollGeomancer();
		//       g.pos = level.pointToCell(center);
		//       Buff.affect(g, GnollGeomancer.RockArmor.class).setShield(50);
		//       level.mobs.add(g);
		const spd::Ref<actors::mobs::Mob> g =
			newMobFromRegistry(kGnollGeomancerName, "MineGiantRoom::paint");
		g->pos = level.pointToCell(roomCenter);
		(void)kLinkRockArmor;
		actors::buffs::Buff::affect<actors::mobs::GnollGeomancer::RockArmor>(
			g, kRockArmorName)->setShield(50);
		level.mobs.add(g);
	} else if (questType == MineQuest::Type::FUNGI) {
		Painter::fillEllipse(level, *this, 2, Terrain::HIGH_GRASS);

		Painter::fillEllipse(level, *this, 3, Terrain::GRASS);

		Painter::fillEllipse(level, *this, 4, Terrain::HIGH_GRASS);
		Painter::fillEllipse(level, *this, 5, Terrain::GRASS);

		const Point p = center();
		const spd::Ref<actors::mobs::Mob> m =
			newMobFromRegistry(kFungalCoreName, "MineGiantRoom::paint");
		m->pos = level.pointToCell(p);
		level.mobs.add(m);
	} else {
		Painter::fillEllipse(level, *this, 3, Terrain::EMPTY);
	}
}

const char* MineGiantRoom::javaClassName() const {
	return kMineGiantRoomName;
}

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredMineGiantRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineGiantRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MineGiantRoom);

}  // namespace
