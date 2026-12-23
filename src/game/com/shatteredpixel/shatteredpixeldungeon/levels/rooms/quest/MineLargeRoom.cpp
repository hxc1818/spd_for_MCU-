// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineLargeRoom
// (SPN v4.0.3), implementation. MineLargeRoom.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineLargeRoom.h"

#include <cmath>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollSapper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GnollRockfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kMineLargeRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineLargeRoom";
const char* const kCrystalGuardianName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian";
const char* const kFungalSentryName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSentry";
const char* const kGnollGuardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard";
const char* const kGnollSapperName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper";

// Java indexes level.map[cell] unchecked.
int32_t& mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Registry-backed `new` (see MineGiantRoom.cpp).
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

MineLargeRoom::MineLargeRoom() : MineCaveRoom() {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() (:45-48)
std::array<float, 3> MineLargeRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public int minHeight() (:50-53) / minWidth() (:55-58)
int MineLargeRoom::minHeight() const {
	return 11;
}

int MineLargeRoom::minWidth() const {
	return 11;
}

// Java: @Override protected float fill() (:60-63)
float MineLargeRoom::fill() const {
	return 0.55f;
}

// Java: @Override public int mobSpawnWeight() (:65-70) -- C++ SHADOW, see the
// header note.
int MineLargeRoom::mobSpawnWeight() const {
	return 1;
}

// Java: private void findInternalCells(Level level, int cell,
//                                      ArrayList<Integer> internalCells)
// (:217-224)
namespace {

void findInternalCells(Level& level, int cell,
                       spd::ArrayList<int32_t>& internalCells) {
	for (const int32_t i : PathFinder::NEIGHBOURS4) {
		if (!internalCells.contains(cell + i) &&
		    mapAt(level, cell + i, "MineLargeRoom::findInternalCells") !=
			    Terrain::MINE_CRYSTAL) {
			internalCells.add(cell + i);
			findInternalCells(level, cell + i, internalCells);
		}
	}
}

}  // namespace

// Java: @Override public void paint(Level level) (:72-215)
void MineLargeRoom::paint(Level& level) {
	paintCaveBase(level);

	const MineQuest::Type questType = MineQuest::type();
	if (questType == MineQuest::Type::CRYSTAL) {
		Painter::fillEllipse(level, *this, 3, Terrain::MINE_CRYSTAL);
		Painter::fillEllipse(level, *this, 4, Terrain::EMPTY);

		const Point p = random(5);
		spd::ArrayList<int32_t> internalcells;
		findInternalCells(level, level.pointToCell(p), internalcells);

		// we want to ensure that every internal cell has no way out, even
		// diagonally
		for (const int32_t i : internalcells) {
			for (const int32_t j : PathFinder::CIRCLE8) {
				if (!internalcells.contains(i + j) &&
				    mapAt(level, i + j,
				          "MineLargeRoom::paint") != Terrain::MINE_CRYSTAL) {
					mapAt(level, i, "MineLargeRoom::paint") =
						Terrain::MINE_CRYSTAL;
					break;
				}
			}
		}

		for (int i = 0; i < width() * height() / 4; i++) {
			const Point r = random(1);
			if (mapAt(level, level.pointToCell(r),
			          "MineLargeRoom::paint") != Terrain::WALL) {
				Painter::set(level, r, Terrain::MINE_CRYSTAL);
			}
		}

		const spd::Ref<actors::mobs::Mob> m =
			newMobFromRegistry(kCrystalGuardianName, "MineLargeRoom::paint");
		m->pos = level.pointToCell(p);
		level.mobs.add(m);
		Painter::set(level, p, Terrain::EMPTY);
	} else if (questType == MineQuest::Type::GNOLL) {
		Painter::fillEllipse(level, *this, 3, Terrain::EMPTY);

		// connections to non-secret rooms have a 9/10 chance to become empty,
		// otherwise wall
		sealMineDoors();

		const spd::ArrayList<spd::Ref<Room::Door>> doors = wallDoors();

		const int sapperPos = level.pointToCell(random(5));
		const spd::Ref<actors::mobs::Mob> s =
			newMobFromRegistry(kGnollSapperName, "MineLargeRoom::paint");
		s->pos = sapperPos;
		// Java: s.spawnPos = s.pos; -- the registry entry is GnollSapper.
		static_cast<actors::mobs::GnollSapper&>(*s).spawnPos = s->pos;
		level.mobs.add(s);

		int guardPos;
		do {
			guardPos =
				sapperPos + PathFinder::NEIGHBOURS8[static_cast<size_t>(
					             Random::Int(8))];
		} while (mapAt(level, guardPos, "MineLargeRoom::paint") !=
		         Terrain::EMPTY);
		const spd::Ref<actors::mobs::Mob> g =
			newMobFromRegistry(kGnollGuardName, "MineLargeRoom::paint");
		g->pos = guardPos;
		level.mobs.add(g);
		// Java: s.linkPartner(g);
		static_cast<actors::mobs::GnollSapper&>(*s).linkPartner(g.get());

		const int barricades = Random::Int(2) == 0 ? 2 : 1;
		for (int i = 0; i < barricades; i++) {
			const int barricadePos =
				sapperPos + PathFinder::NEIGHBOURS8[static_cast<size_t>(
					             Random::Int(8))];
			if (mapAt(level, barricadePos, "MineLargeRoom::paint") ==
				    Terrain::EMPTY &&
			    barricadePos != guardPos) {
				Painter::set(level, barricadePos, Terrain::BARRICADE);
			} else {
				i--;
			}
		}

		// Java calls Rect.square(), which uses the VIRTUAL width()/height() and
		// therefore Room's inclusive edges. The ported Rect::square() would use
		// the exclusive ones (Room.h's shadowing note), so compute it here.
		const int area = width() * height();
		const int traps = area > 150 ? 3 : 2;
		for (int i = 0; i < traps; i++) {
			// Java: Point r;
			//       do { r = random(2); } while (level.map[level.pointToCell(r)]
			//               != Terrain.EMPTY
			//               || level.pointToCell(r) == sapperPos
			//               || level.pointToCell(r) == guardPos);
			//       Painter.set(level, r, Terrain.TRAP);
			//       level.setTrap(new GnollRockfallTrap().reveal(),
			//                     level.pointToCell(r));
			Point r;
			int cell;
			do {
				r = random(2);
				cell = level.pointToCell(r);
			} while (mapAt(level, cell, "MineLargeRoom::paint") !=
				         Terrain::EMPTY ||
			         cell == sapperPos || cell == guardPos);
			Painter::set(level, r, Terrain::TRAP);
			const spd::Ref<traps::Trap> trap =
				spd::makeRef<traps::GnollRockfallTrap>();
			trap->reveal();
			level.setTrap(trap, cell);
		}

		for (const Point& p : getPoints()) {
			const int cell = level.pointToCell(p);
			if (mapAt(level, cell, "MineLargeRoom::paint") ==
				    Terrain::EMPTY &&
			    cell != sapperPos && cell != guardPos) {
				float dist = 1000;
				for (const spd::Ref<Room::Door>& d : doors) {
					dist = spd::Math::min(dist, Point::distance(p, *d));
				}
				dist = spd::game::com::watabou::utils::GameMath::gate(
					1.0f, dist - 0.5f, 4.0f);
				const float val = Random::Float(static_cast<float>(
					std::pow(static_cast<double>(dist), 2)));
				if (val <= 0.75f || dist <= 1) {
					Painter::set(level, cell, Terrain::MINE_BOULDER);
				} else if (val <= 5.0f && dist <= 3) {
					Painter::set(level, cell, Terrain::EMPTY_DECO);
				}
			}
		}
	} else if (questType == MineQuest::Type::FUNGI) {
		for (const Point& p : getPoints()) {
			const int cell = level.pointToCell(p);
			if (mapAt(level, cell, "MineLargeRoom::paint") ==
			    Terrain::EMPTY) {
				mapAt(level, cell, "MineLargeRoom::paint") =
					Terrain::HIGH_GRASS;
			}
		}

		Painter::fillEllipse(level, *this, 3, Terrain::GRASS);

		for (int i = 0; i < width() * height() / 6; i++) {
			const Point r = random(1);
			if (mapAt(level, level.pointToCell(r),
			          "MineLargeRoom::paint") != Terrain::WALL) {
				Painter::set(level, r, Terrain::HIGH_GRASS);
			}
		}

		Point p = center();
		const spd::Ref<actors::mobs::Mob> m =
			newMobFromRegistry(kFungalSentryName, "MineLargeRoom::paint");
		m->pos = level.pointToCell(p);
		level.mobs.add(m);
		Painter::set(level, p, Terrain::GRASS);

		// no high grass directly above the sentry
		p.y--;
		Painter::set(level, p, Terrain::GRASS);
	} else {
		Painter::fillEllipse(level, *this, 3, Terrain::EMPTY);
	}
}

const char* MineLargeRoom::javaClassName() const {
	return kMineLargeRoomName;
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

const bool kRegisteredMineLargeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineLargeRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MineLargeRoom);

}  // namespace
