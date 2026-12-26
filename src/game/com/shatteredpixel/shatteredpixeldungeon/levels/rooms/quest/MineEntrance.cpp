// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineEntrance
// (SPN v4.0.3), implementation. MineEntrance.h owns the scope, the base-class
// note and the quest-type seam.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineEntrance.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kMineEntranceName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineEntrance";
const char* const kQuestExitName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MineEntrance$QuestExit";
const char* const kSecretRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretRoom";

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t javaMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

// Java indexes level.map[cell] unchecked.
int32_t& mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java indexes patch[i] unchecked.
uint8_t& patchAt(BoolArray& patch, int index, const char* where) {
	if (index < 0 || static_cast<size_t>(index) >= patch.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: patch[%d], length %d", where, index,
		                        static_cast<int>(patch.size()));
	}
	return patch[static_cast<size_t>(index)];
}

}  // namespace

// ---------------------------------------------------------------------------
// MineQuest -- the Blacksmith.Quest.Type() seam
// ---------------------------------------------------------------------------

MineQuest::TypeFn MineQuest::typeFn_ = nullptr;

void MineQuest::setTypeFn(TypeFn fn) {
	typeFn_ = fn;
}

MineQuest::TypeFn MineQuest::typeFn() {
	return typeFn_;
}

MineQuest::Type MineQuest::type() {
	// A test/provider override wins; otherwise Java reads
	// Blacksmith.Quest.Type() directly (Blacksmith is ported).
	if (typeFn_ != nullptr) {
		return typeFn_();
	}
	switch (actors::mobs::npcs::Blacksmith::Quest::Type()) {
	case actors::mobs::npcs::Blacksmith::Quest::CRYSTAL:
		return Type::CRYSTAL;
	case actors::mobs::npcs::Blacksmith::Quest::GNOLL:
		return Type::GNOLL;
	case actors::mobs::npcs::Blacksmith::Quest::FUNGI:
		return Type::FUNGI;
	default:
		return Type::NONE;
	}
}

// ---------------------------------------------------------------------------
// MineCaveRoom -- the unported CaveRoom/PatchRoom chain
// ---------------------------------------------------------------------------

// Java: StandardRoom's `{ setSizeCat(); }` runs with the runtime class's
// sizeCatProbs(). DeferSizeCat defers that one draw to the concrete room's
// constructor (StandardRoom.h).
MineCaveRoom::MineCaveRoom() : StandardRoom(DeferSizeCat{}) {}

// Java: CaveRoom.sizeCatProbs() (:31-33)
std::array<float, 3> MineCaveRoom::sizeCatProbs() const {
	return {4.0f, 2.0f, 1.0f};
}

// Java: CaveRoom.minWidth() (:41-43) / minHeight() (:36-38)
int MineCaveRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

int MineCaveRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: CaveRoom.fill() (:46-53) -- ~30% at 4x4 to ~60% at 18x18.
float MineCaveRoom::fill() const {
	const int scale = spd::Math::min(javaMul(width(), height()), 18 * 18);
	return 0.30f + static_cast<float>(scale) / 1024.0f;
}

// Java: CaveRoom.clustering() (:56-58)
int MineCaveRoom::clustering() const {
	return 3;
}

// Java: CaveRoom.ensurePath() (:61-63)
bool MineCaveRoom::ensurePath() const {
	return connected.size() > 0;
}

// Java: CaveRoom.cleanEdges() (:66-68)
bool MineCaveRoom::cleanEdges() const {
	return true;
}

// Java: PatchRoom.setupPatch(Level) (PatchRoom.java:40-92)
void MineCaveRoom::setupPatch(Level& level) {
	int attempts = 0;
	if (ensurePath()) {
		float fillRate = fill();
		PathFinder::setMapSize(width() - 2, height() - 2);
		bool valid;
		do {
			patch_ = Patch::generate(width() - 2, height() - 2, fillRate,
			                         clustering(), true);
			int startPoint = level.pointToCell(center());
			for (const spd::Ref<Room::Door>& door : connected.values()) {
				if (!door) {
					spd::throwJavaException(
						"NullPointerException",
						"MineCaveRoom::setupPatch: connected room has no Door");
				}
				if (door->x == left) {
					startPoint = xyToPatchCoords(door->x + 1, door->y);
					patchAt(patch_, startPoint, "MineCaveRoom::setupPatch") =
						0;
					patchAt(patch_, xyToPatchCoords(door->x + 2, door->y),
					        "MineCaveRoom::setupPatch") = 0;
				} else if (door->x == right) {
					startPoint = xyToPatchCoords(door->x - 1, door->y);
					patchAt(patch_, startPoint, "MineCaveRoom::setupPatch") =
						0;
					patchAt(patch_, xyToPatchCoords(door->x - 2, door->y),
					        "MineCaveRoom::setupPatch") = 0;
				} else if (door->y == top) {
					startPoint = xyToPatchCoords(door->x, door->y + 1);
					patchAt(patch_, startPoint, "MineCaveRoom::setupPatch") =
						0;
					patchAt(patch_, xyToPatchCoords(door->x, door->y + 2),
					        "MineCaveRoom::setupPatch") = 0;
				} else if (door->y == bottom) {
					startPoint = xyToPatchCoords(door->x, door->y - 1);
					patchAt(patch_, startPoint, "MineCaveRoom::setupPatch") =
						0;
					patchAt(patch_, xyToPatchCoords(door->x, door->y - 2),
					        "MineCaveRoom::setupPatch") = 0;
				}
			}

			PathFinder::buildDistanceMap(
				startPoint,
				spd::game::com::watabou::utils::BArray::not_(patch_,
				                                             nullptr));

			valid = true;
			for (size_t i = 0; i < patch_.size(); i++) {
				if (!patch_[i] &&
				    PathFinder::distance[i] == INT32_MAX) {
					valid = false;
					break;
				}
			}
			attempts++;
			if (attempts > 100) {
				fillRate -= 0.01f;
				attempts = 0;
			}
		} while (!valid);
		PathFinder::setMapSize(level.width(), level.height());
	} else {
		patch_ = Patch::generate(width() - 2, height() - 2, fill(),
		                         clustering(), true);
	}
	if (cleanEdges()) {
		cleanDiagonalEdges();
	}
}

// Java: PatchRoom.fillPatch(Level, int terrain) (PatchRoom.java:95-104)
void MineCaveRoom::fillPatch(Level& level, int terrain) {
	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			const int patchIndex = xyToPatchCoords(j, i);
			if (patchAt(patch_, patchIndex, "MineCaveRoom::fillPatch")) {
				mapAt(level, i * level.width() + j,
				      "MineCaveRoom::fillPatch") = terrain;
			}
		}
	}
}

// Java: PatchRoom.cleanDiagonalEdges() (PatchRoom.java:108-134)
void MineCaveRoom::cleanDiagonalEdges() {
	if (patch_.empty()) return;

	const int pWidth = width() - 2;
	if (pWidth == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "MineCaveRoom::cleanDiagonalEdges: %% by 0");
	}

	for (int i = 0; i < static_cast<int>(patch_.size()) - pWidth; i++) {
		if (!patch_[static_cast<size_t>(i)]) continue;

		// we don't need to check above because we are either at the top
		// or have already dealt with those tiles

		// down-left
		if (i % pWidth != 0) {
			if (patch_[static_cast<size_t>(i - 1 + pWidth)] &&
			    !(patch_[static_cast<size_t>(i - 1)] ||
			      patch_[static_cast<size_t>(i + pWidth)])) {
				patch_[static_cast<size_t>(i - 1 + pWidth)] = 0;
			}
		}

		// down-right
		if ((i + 1) % pWidth != 0) {
			if (patch_[static_cast<size_t>(i + 1 + pWidth)] &&
			    !(patch_[static_cast<size_t>(i + 1)] ||
			      patch_[static_cast<size_t>(i + pWidth)])) {
				patch_[static_cast<size_t>(i + 1 + pWidth)] = 0;
			}
		}
	}
}

// Java: PatchRoom.xyToPatchCoords(int x, int y) (PatchRoom.java:136-138)
int MineCaveRoom::xyToPatchCoords(int x, int y) const {
	return (x - left - 1) + ((y - top - 1) * (width() - 2));
}

// Java: CaveRoom.paint(Level) (:71-80)
void MineCaveRoom::paintCaveBase(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const spd::Ref<Room::Door>& door : connected.values()) {
		if (!door) {
			spd::throwJavaException(
				"NullPointerException",
				"MineCaveRoom::paintCaveBase: connected room has no Door");
		}
		door->set(Room::Door::Type::REGULAR);
	}

	setupPatch(level);
	fillPatch(level, Terrain::WALL);
}

// Java: the repeated door-sealing block (MineEntrance.java:114-123,
// MineGiantRoom.java:84-93, MineLargeRoom.java:109-118,
// MineSmallRoom.java:68-77)
void MineCaveRoom::sealMineDoors() {
	for (Room* const n : connected.keySet()) {
		const spd::Ref<Room::Door> door = connected.get(n);
		if (!door) {
			spd::throwJavaException(
				"NullPointerException",
				"MineCaveRoom::sealMineDoors: connected room has no Door");
		}
		if (!n->isInstanceOf(kSecretRoomName) &&
		    door->type == Room::Door::Type::REGULAR) {
			if (Random::Int(10) == 0) {
				door->set(Room::Door::Type::EMPTY);
			} else {
				door->set(Room::Door::Type::WALL);
			}
			door->lockTypeChanges(true);
		}
	}
}

// Java: the repeated `ArrayList<Door> doors` collection (MineEntrance.java:
// 125-130 and siblings)
spd::ArrayList<spd::Ref<Room::Door>> MineCaveRoom::wallDoors() const {
	spd::ArrayList<spd::Ref<Room::Door>> doors;
	for (const spd::Ref<Room::Door>& d : connected.values()) {
		if (!d) {
			spd::throwJavaException(
				"NullPointerException",
				"MineCaveRoom::wallDoors: connected room has no Door");
		}
		if (d->type == Room::Door::Type::WALL) {
			doors.add(d);
		}
	}
	return doors;
}

// ---------------------------------------------------------------------------
// MineEntrance
// ---------------------------------------------------------------------------

// One sizeCat draw with the {1,0,0} table (StandardRoom.h's DeferSizeCat note).
MineEntrance::MineEntrance() : MineCaveRoom() {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() (:47-50)
std::array<float, 3> MineEntrance::sizeCatProbs() const {
	return {1.0f, 0.0f, 0.0f};
}

// Java: @Override public int minWidth() (:52-55) / minHeight() (:57-60)
int MineEntrance::minWidth() const {
	return spd::Math::max(MineCaveRoom::minWidth(), 7);
}

int MineEntrance::minHeight() const {
	return spd::Math::max(MineCaveRoom::minHeight(), 7);
}

// Java: @Override public boolean isEntrance() (:62-65)
bool MineEntrance::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level) (:67-150)
void MineEntrance::paint(Level& level) {
	paintCaveBase(level);

	int entrance;
	bool valid;
	do {
		valid = false;
		entrance = level.pointToCell(random(3));
		for (const int32_t i : PathFinder::NEIGHBOURS9) {
			if (mapAt(level, entrance + i, "MineEntrance::paint") !=
			    Terrain::WALL) {
				valid = true;
			}
		}
		if (height() == 7 && width() == 7) {
			valid = true;
		}
	} while (level.findMob(entrance) != nullptr || !valid);
	Painter::set(level, entrance, Terrain::ENTRANCE_SP);

	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, entrance + i, Terrain::EMPTY_SP);
	}

	const spd::Ref<QuestExit> vis = spd::makeRef<QuestExit>();
	const Point e = level.cellToPoint(entrance);
	vis->pos(e.x - 1, e.y - 1);
	level.customTiles.add(vis);

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::BRANCH_ENTRANCE,
		Dungeon::depth, 0, features::LevelTransition::Type::BRANCH_EXIT));

	const MineQuest::Type questType = MineQuest::type();
	if (questType == MineQuest::Type::CRYSTAL) {
		for (int i = 0; i < width() * height() / 2; i++) {
			const Point r = random(1);
			const int cell = level.pointToCell(r);
			if (level.distance(cell, entrance) > 1 &&
			    mapAt(level, cell, "MineEntrance::paint") != Terrain::WALL) {
				Painter::set(level, r, Terrain::MINE_CRYSTAL);
			}
		}
	} else if (questType == MineQuest::Type::GNOLL) {
		// connections to non-secret rooms have a 9/10 chance to become empty,
		// otherwise wall
		sealMineDoors();

		const spd::ArrayList<spd::Ref<Room::Door>> doors = wallDoors();

		for (const Point& p : getPoints()) {
			const int cell = level.pointToCell(p);
			if (level.distance(cell, entrance) > 1 &&
			    mapAt(level, cell, "MineEntrance::paint") == Terrain::EMPTY) {
				float dist = 1000;
				for (const spd::Ref<Room::Door>& d : doors) {
					dist = spd::Math::min(dist, Point::distance(p, *d));
				}
				dist = GameMath::gate(1.0f, dist - 0.5f, 5.0f);
				const float val = Random::Float(
					static_cast<float>(std::pow(static_cast<double>(dist), 2)));
				if (val <= 0.75f || dist <= 1) {
					Painter::set(level, cell, Terrain::MINE_BOULDER);
				} else if (val <= 5.0f && dist <= 3) {
					Painter::set(level, cell, Terrain::EMPTY_DECO);
				}
			}
		}
	}
	// Java's else (FUNGI or no quest): no extra decoration.
}

const char* MineEntrance::javaClassName() const {
	return kMineEntranceName;
}

// ---------------------------------------------------------------------------
// MineEntrance::QuestExit (:152-192)
// ---------------------------------------------------------------------------

// Java's instance initializer (:154-158): texture = CAVES_QUEST;
// tileW = tileH = 3. The texture cannot be loaded without Assets (unported).
MineEntrance::QuestExit::QuestExit() {
	textureAsset = Assets::Environment::CAVES_QUEST;
	tileW = 3;
	tileH = 3;
}

const char* MineEntrance::QuestExit::name(int x, int y) {
	// Java: if (tileX == 1 && tileY == 1) return Messages.get(this, "name");
	//       return super.name(tileX, tileY);
	if (x == 1 && y == 1) {
		static const messages::MessageClass kChain{kQuestExitName, nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "name");
		return kText.c_str();
	}
	return CustomTilemap::name(x, y);
}

const char* MineEntrance::QuestExit::desc(int x, int y) {
	// Java: if (tileX == 1 && tileY == 1) return Messages.get(this, "desc");
	//       return super.desc(tileX, tileY);
	if (x == 1 && y == 1) {
		static const messages::MessageClass kChain{kQuestExitName, nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "desc");
		return kText.c_str();
	}
	return CustomTilemap::desc(x, y);
}

spd::Ref<spd::game::com::watabou::noosa::Image>
MineEntrance::QuestExit::image(int x, int y) {
	// Java: if (tileX == 1 && tileY == 1) return super.image(...); else null.
	if (x == 1 && y == 1) {
		return CustomTilemap::image(x, y);
	}
	return nullptr;
}

const char* MineEntrance::QuestExit::javaClassName() const {
	return kQuestExitName;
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

const bool kRegisteredMineEntrance = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineEntrance",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MineEntrance);

const bool kRegisteredMineEntranceQuestExit = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineEntrance$"
	"QuestExit",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MineEntrance::QuestExit);

}  // namespace
