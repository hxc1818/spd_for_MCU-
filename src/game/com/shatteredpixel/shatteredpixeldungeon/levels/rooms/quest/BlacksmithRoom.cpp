// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.BlacksmithRoom
// (SPN v4.0.3), implementation. BlacksmithRoom.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/BlacksmithRoom.h"

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kBlacksmithRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom";
const char* const kQuestEntranceName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom$QuestEntrance";
const char* const kSmithyVisualsName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom$SmithyVisuals";
const char* const kFurnaceOverhangName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom$FurnaceOverhang";
const char* const kBlacksmithNpcName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith";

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

// Java indexes level.map[cell] unchecked.
int32_t mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

BlacksmithRoom::BlacksmithRoom() : StandardRoom() {}

// Java: @Override public int minWidth() (:44-47) / minHeight() (:49-52)
int BlacksmithRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 8);
}

int BlacksmithRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 8);
}

// Java: public void paint(Level level) (:54-124)
void BlacksmithRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 2, Terrain::EMPTY_SP);
	Painter::fill(level, left + 2, top + 1, width() - 4, 1,
	              Terrain::REGION_DECO_ALT);

	for (const spd::Ref<Door>& door : connected.values()) {
		if (!door) {
			spd::throwJavaException(
				"NullPointerException",
				"BlacksmithRoom::paint: connected room has no Door");
		}
		door->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *door, 1, Terrain::EMPTY);
	}

	Painter::fill(level, *this, 2, Terrain::EMPTY_SP);

	const spd::Ref<actors::mobs::Mob> npc =
		newMobFromRegistry(kBlacksmithNpcName, "BlacksmithRoom::paint");
	npc->pos = left + 3 + (level.width() * (top + 3));
	level.mobs.add(npc);

	Painter::set(level, npc->pos + 1, Terrain::CUSTOM_DECO_WTR);
	Painter::set(level, npc->pos + 1 - level.width(), Terrain::CUSTOM_DECO);
	Painter::set(level, npc->pos - level.width(), Terrain::CUSTOM_DECO);
	Painter::set(level, npc->pos - 1 - level.width(), Terrain::CUSTOM_DECO);

	int equipPos = right - 3 + (bottom - 3) * level.width();
	if (height() == 8) {
		equipPos += level.width();
	}
	for (int i = 0; i < 2; i++) {
		// Java: Generator.random(Random.oneOf(ARMOR, WEAPON, MISSILE))
		items::Generator::Category categories[3] = {
			items::Generator::Category::ARMOR,
			items::Generator::Category::WEAPON,
			items::Generator::Category::MISSILE,
		};
		level.drop(
			items::Generator::random(Random::oneOf(categories, 3)),
			equipPos);
		Painter::set(level, equipPos, Terrain::PEDESTAL);
		equipPos--;
	}

	bool entranceOnLeft = Random::Int(2) == 0;
	for (const spd::Ref<Door>& d : connected.values()) {
		if (d->y <= top + 2) {
			if (d->x <= left + 1) {
				entranceOnLeft = false;
			} else if (d->x >= right - 1) {
				entranceOnLeft = true;
			}
		}
	}

	const int entrancePos =
		(top + 1) * level.width() + (entranceOnLeft ? left + 1 : right - 1);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrancePos, features::LevelTransition::Type::BRANCH_EXIT,
		Dungeon::depth, Dungeon::branch + 1,
		features::LevelTransition::Type::BRANCH_ENTRANCE));
	Painter::set(level, entrancePos, Terrain::EXIT);

	const spd::Ref<QuestEntrance> vis = spd::makeRef<QuestEntrance>();
	vis->pos(entrancePos, level);
	level.customTiles.add(vis);

	const spd::Ref<SmithyVisuals> vis2 = spd::makeRef<SmithyVisuals>();
	vis2->setRect(left + 2, top + 2, width() - 4, height() - 4);
	level.customTiles.add(vis2);

	const spd::Ref<FurnaceOverhang> furnace = spd::makeRef<FurnaceOverhang>();
	const Point p = level.cellToPoint(npc->pos);
	furnace->setRect(p.x - 1, p.y - 2, 1, 1);
	level.customWalls.add(furnace);
}

// Java: @Override public boolean canConnect(Room r) (:126-133)
// C++ SHADOW of Room::canConnect(Room).
bool BlacksmithRoom::canConnect(Room& r) const {
	if (r.isExit()) {
		// prevents confusion where smith exit and floor exit are very close to
		// each other
		return false;
	}
	return Room::canConnect(r);
}

// Java: @Override public int maxConnections(int direction) (:135-142)
int BlacksmithRoom::maxConnections(int direction) const {
	if (direction == TOP) {
		return 1;
	}
	return Room::maxConnections(direction);
}

// Java: @Override public boolean canConnect(Point p) (:144-153)
// single top connection can only be at corners, no left/right connection at
// corner. C++ SHADOW of Room::canConnect(Point).
bool BlacksmithRoom::canConnect(const Point& p) const {
	if (p.y == top && p.x != left + 1 && p.x != right - 1) {
		return false;
	} else if (p.y == top + 1) {
		return false;
	}
	return Room::canConnect(p);
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:155-158)
bool BlacksmithRoom::canPlaceCharacter(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:160-163)
bool BlacksmithRoom::canPlaceItem(const Point& p, Level& l) const {
	return l.map[static_cast<size_t>(l.pointToCell(p))] == Terrain::EMPTY;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:165-168)
bool BlacksmithRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceTrap(Point p) (:170-173)
bool BlacksmithRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceWater(Point p) (:175-178)
bool BlacksmithRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                         int mergeTerrain) (:180-183)
bool BlacksmithRoom::canMerge(Level& l, Room& other, const Point& p,
                              int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return false;
}

const char* BlacksmithRoom::javaClassName() const {
	return kBlacksmithRoomName;
}

// ---------------------------------------------------------------------------
// QuestEntrance (:185-210)
// ---------------------------------------------------------------------------

// Java's instance initializer (:187-192): texture = CAVES_QUEST;
// tileW = tileH = 1.
BlacksmithRoom::QuestEntrance::QuestEntrance() {
	textureAsset = Assets::Environment::CAVES_QUEST;
	tileW = 1;
	tileH = 1;
}

const char* BlacksmithRoom::QuestEntrance::name(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "name");
	static const messages::MessageClass kChain{kQuestEntranceName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "name");
	return kText.c_str();
}

const char* BlacksmithRoom::QuestEntrance::desc(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "desc");
	static const messages::MessageClass kChain{kQuestEntranceName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "desc");
	return kText.c_str();
}

const char* BlacksmithRoom::QuestEntrance::javaClassName() const {
	return kQuestEntranceName;
}

// ---------------------------------------------------------------------------
// SmithyVisuals (:212-271)
// ---------------------------------------------------------------------------

// Java's instance initializer (:214-217): texture = CAVES_QUEST. tileW/tileH
// stay 1 until setRect() gives the visual its real size.
BlacksmithRoom::SmithyVisuals::SmithyVisuals() {
	textureAsset = Assets::Environment::CAVES_QUEST;
}

const char* BlacksmithRoom::SmithyVisuals::name(int x, int y) {
	// Java (:254-261): if the level cell is CUSTOM_DECO/CUSTOM_DECO_WTR return
	// Messages.get(this, "name"); else super.name(...).
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"SmithyVisuals::name: Dungeon.level is null");
	}
	const int cell =
		(tileX + x) + (tileY + y) * Dungeon::level->width();
	const int32_t terrain = mapAt(*Dungeon::level, cell, "SmithyVisuals::name");
	if (terrain == Terrain::CUSTOM_DECO ||
	    terrain == Terrain::CUSTOM_DECO_WTR) {
		static const messages::MessageClass kChain{kSmithyVisualsName,
		                                           nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "name");
		return kText.c_str();
	}
	return CustomTilemap::name(x, y);
}

const char* BlacksmithRoom::SmithyVisuals::desc(int x, int y) {
	// Java (:263-270), same shape as name().
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"SmithyVisuals::desc: Dungeon.level is null");
	}
	const int cell =
		(tileX + x) + (tileY + y) * Dungeon::level->width();
	const int32_t terrain = mapAt(*Dungeon::level, cell, "SmithyVisuals::desc");
	if (terrain == Terrain::CUSTOM_DECO ||
	    terrain == Terrain::CUSTOM_DECO_WTR) {
		static const messages::MessageClass kChain{kSmithyVisualsName,
		                                           nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "desc");
		return kText.c_str();
	}
	return CustomTilemap::desc(x, y);
}

const char* BlacksmithRoom::SmithyVisuals::javaClassName() const {
	return kSmithyVisualsName;
}

// ---------------------------------------------------------------------------
// FurnaceOverhang (:273-289)
// ---------------------------------------------------------------------------

// Java's instance initializer (:275-279): texture = CAVES_QUEST.
BlacksmithRoom::FurnaceOverhang::FurnaceOverhang() {
	textureAsset = Assets::Environment::CAVES_QUEST;
}

const char* BlacksmithRoom::FurnaceOverhang::javaClassName() const {
	return kFurnaceOverhangName;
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

const bool kRegisteredBlacksmithRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		BlacksmithRoom);

const bool kRegisteredBlacksmithQuestEntrance = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom$QuestEntrance",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		BlacksmithRoom::QuestEntrance);

const bool kRegisteredSmithyVisuals = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom$SmithyVisuals",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		BlacksmithRoom::SmithyVisuals);

const bool kRegisteredFurnaceOverhang = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"BlacksmithRoom$FurnaceOverhang",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		BlacksmithRoom::FurnaceOverhang);

}  // namespace
