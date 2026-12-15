// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultEntranceRoom
// (SPN v4.0.3). See VaultEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultEntranceRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

void VaultEntranceRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	const Point c = center();

	Painter::set(level, c.x - 3, c.y - 3, Terrain::WALL);
	Painter::set(level, c.x + 3, c.y - 3, Terrain::WALL);
	Painter::set(level, c.x - 3, c.y + 3, Terrain::WALL);
	Painter::set(level, c.x + 3, c.y + 3, Terrain::WALL);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultEntranceRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *entry.value, 3, Terrain::EMPTY);
	}

	Painter::set(level, c.x - 2, c.y - 2, Terrain::REGION_DECO);
	Painter::set(level, c.x + 2, c.y - 2, Terrain::REGION_DECO);
	Painter::set(level, c.x - 2, c.y + 2, Terrain::REGION_DECO);
	Painter::set(level, c.x + 2, c.y + 2, Terrain::REGION_DECO);

	Painter::fill(level, left + 2, top + 4, 7, 3, Terrain::CUSTOM_DECO_EMPTY);
	Painter::fill(level, left + 4, top + 2, 3, 7, Terrain::CUSTOM_DECO_EMPTY);

	// UNPORTED: Carpet carpet = new Carpet(); carpet.setRect(left+2, top+4, 7,
	// 3); level.customTiles.add(carpet); (and the 3x7 carpet). Carpet
	// (tiles.custom) is a registry stub with no C++ header.

	// UNPORTED: QuestEntranceInternal vis = new QuestEntranceInternal();
	// vis.pos(c.x-1, c.y-1); level.customTiles.add(vis). The nested
	// CustomTilemap needs Assets.Environment.CITY_QUEST and Tilemap visuals.

	// UNPORTED: AmbitiousImpRoom.WallBanners vis2 = new
	// AmbitiousImpRoom.WallBanners(); vis2.pos(left+2, top+1);
	// level.customTerrain.add(vis2). AmbitiousImpRoom is unported.

	spd::ArrayList<Point> pedestalCandidates;
	pedestalCandidates.add(Point(left + 2, c.y));
	pedestalCandidates.add(Point(right - 2, c.y));
	pedestalCandidates.add(Point(c.x, top + 2));
	pedestalCandidates.add(Point(c.x, bottom - 2));

	Point furthest;
	bool hasFurthest = false;
	float furthestDist = 0;
	for (const Point& p : pedestalCandidates) {
		float dist = 0;
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"VaultEntranceRoom::paint(): connected room has no Door "
					"yet");
			}
			dist += Point::distance(p, *entry.value);
		}
		if (!hasFurthest || dist > furthestDist) {
			furthest.set(p);
			hasFurthest = true;
			furthestDist = dist;
		}
	}
	if (!hasFurthest) {
		// Java would NPE below on a null `furthest`; the candidate list is
		// never empty, so this is only defensive.
		spd::throwJavaException("NullPointerException",
		                        "VaultEntranceRoom::paint(): no pedestal "
		                        "candidate");
	}

	// disabled pedestals for now, they don't look great with the new carpet
	// Painter.set(level, furthest, Terrain.PEDESTAL);

	int ofs = 0;
	if (furthest.x == c.x) {
		// Painter.fill(level, furthest.x-1, furthest.y, 3, 1, Terrain.PEDESTAL);
		ofs = 1;
	} else {
		// Painter.fill(level, furthest.x, furthest.y-1, 1, 3, Terrain.PEDESTAL);
		ofs = level.width();
	}

	const bool addTorch = Dungeon::isChallenged(Challenges::DARKNESS);
	// The Torch/VaultBeacon drops are unported (VaultBeacon, Torch and
	// Level::drop); the draw is kept for RNG parity.
	switch (Random::Int(3)) {
	case 0:
		// if (addTorch) level.drop(new Torch(), level.pointToCell(furthest)-ofs);
		// level.drop(new VaultBeacon(), level.pointToCell(furthest));
		// level.drop(new VaultBeacon(), level.pointToCell(furthest)+ofs);
		break;
	case 1:
		// level.drop(new VaultBeacon(), level.pointToCell(furthest)-ofs);
		// if (addTorch) level.drop(new Torch(), level.pointToCell(furthest));
		// level.drop(new VaultBeacon(), level.pointToCell(furthest)+ofs);
		break;
	case 2:
		// level.drop(new VaultBeacon(), level.pointToCell(furthest)-ofs);
		// level.drop(new VaultBeacon(), level.pointToCell(furthest));
		// if (addTorch) level.drop(new Torch(), level.pointToCell(furthest)+ofs);
		break;
	default:
		break;  // Java's switch has no default; Int(3) is 0..2.
	}
	(void)addTorch;
	(void)ofs;

	int entrance;
	do {
		entrance = level.pointToCell(center());
	} while (level.findMob(entrance) != nullptr);

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance,
		features::LevelTransition::Type::BRANCH_ENTRANCE, Dungeon::depth, 0,
		features::LevelTransition::Type::BRANCH_EXIT));
}

bool VaultEntranceRoom::isEntrance() const { return true; }

const char* VaultEntranceRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultEntranceRoom",
	VaultEntranceRoom);

}  // namespace

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
