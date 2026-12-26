// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.RatKingRoom
// (SPN v4.0.3). See RatKingRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/RatKingRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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
namespace secret {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

constexpr const char* kSewerBossEntranceName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"SewerBossEntranceRoom";
constexpr const char* kRatKingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing";
constexpr const char* kCarpetName =
	"com.shatteredpixel.shatteredpixeldungeon.tiles.custom.Carpet";
constexpr const char* kDecoName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$RatKingRoomDeco";
constexpr const char* kStatuesName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$RatKingStatues";
constexpr const char* kOverhangName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$StatueOverhang";

// Java indexes Dungeon.level unchecked; both a null level and a bad cell are
// Java exceptions, never undefined behaviour.
int dungeonWidth() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom: Dungeon.level is null");
	}
	return Dungeon::level->width();
}

int32_t dungeonMapAt(int cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom: Dungeon.level is null");
	}
	if (cell < 0 || cell >= Dungeon::level->length()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RatKingRoom: map index %d, map %d", cell,
		                        Dungeon::level->length());
	}
	return Dungeon::level->map[static_cast<size_t>(cell)];
}

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t levelMapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RatKingRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: `new Carpet()` in paint() (:101-103). Carpet is a CustomTilemap
// subclass that is not ported at this commit, so it comes from the registry
// like any other Bundlable and is adopted as its existing base.
spd::Ref<tiles::CustomTilemap> instantiateCarpet() {
	const spd::Class* const cls = spd::findClass(kCarpetName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom::paint(): class %s is not registered", kCarpetName);
	}
	const spd::Ref<spd::Bundlable> raw(spd::newInstance(cls->name));
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom::paint(): could not instantiate %s", kCarpetName);
	}
	return std::static_pointer_cast<tiles::CustomTilemap>(raw);
}

}  // namespace

// Java: @Override public boolean canConnect(Room r) (:43-47)
// "never connects at the entrance"
bool RatKingRoom::canConnect(Room& r) const {
	if (std::strcmp(r.javaClassName(), kSewerBossEntranceName) == 0) {
		return false;
	}
	return Room::canConnect(r);
}

// Java: @Override public boolean canPlaceWater(Point p) (:49-52)
bool RatKingRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:54-57)
bool RatKingRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceTrap(Point p) (:59-62)
bool RatKingRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public int minWidth() (:66)
int RatKingRoom::minWidth() const {
	return 7;
}

// Java: @Override public int maxWidth() (:67)
int RatKingRoom::maxWidth() const {
	return 7;
}

// Java: @Override public int minHeight() (:68)
int RatKingRoom::minHeight() const {
	return 7;
}

// Java: @Override public int maxHeight() (:69)
int RatKingRoom::maxHeight() const {
	return 7;
}

// Java: public void paint(Level level) (:71-127)
void RatKingRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 2, Terrain::EMPTY_SP);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);
	const int door = level.pointToCell(*entranceDoor);

	// Java names this local `center`, which would shadow center(); renamed.
	const int centerCell = level.pointToCell(center());
	const int w = level.width();

	const int statuePositions[8] = {
		centerCell - 2 - 2 * w,
		centerCell - 2 * w,
		centerCell + 2 - 2 * w,
		centerCell + 2,
		centerCell + 2 + 2 * w,
		centerCell + 2 * w,
		centerCell - 2 + 2 * w,
		centerCell - 2,
	};

	for (int cell : statuePositions) {
		if (level.distance(door, cell) >= 2) {
			Painter::set(level, cell, Terrain::CUSTOM_DECO);
		}
	}

	const spd::Ref<tiles::CustomTilemap> carpet = instantiateCarpet();
	carpet->setRect(left + 2, top + 2, width() - 4, height() - 4);
	level.customTiles.add(carpet);

	const spd::Ref<RatKingRoomDeco> deco = spd::makeRef<RatKingRoomDeco>();
	deco->setRect(left + 1, top + 1, width() - 2, height() - 2);
	level.customTiles.add(deco);

	const spd::Ref<RatKingStatues> statues = spd::makeRef<RatKingStatues>();
	statues->setRect(left + 1, top, width() - 2, height());
	level.customTerrain.add(statues);

	const spd::Ref<StatueOverhang> overhang = spd::makeRef<StatueOverhang>();
	overhang->setRect(left + 1, top, width() - 2, height());
	level.customWalls.add(overhang);

	// Java: RatKing king = new RatKing(); king.pos = center;
	//       level.mobs.add(king);
	// RatKing is not ported at this commit; the registry stub aborts loudly
	// with its Java name. It is adopted as its existing base Mob.
	const spd::Class* const ratKingClass = spd::findClass(kRatKingName);
	if (ratKingClass == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom::paint(): class %s is not registered", kRatKingName);
	}
	const spd::Ref<spd::Bundlable> rawKing(spd::newInstance(ratKingClass->name));
	if (rawKing == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RatKingRoom::paint(): could not instantiate %s", kRatKingName);
	}
	const spd::Ref<actors::mobs::Mob> king =
		std::static_pointer_cast<actors::mobs::Mob>(rawKing);
	king->pos = centerCell;
	level.mobs.add(king);

	for (const Point& p : getPoints()) {
		const int cell = level.pointToCell(p);
		if (cell != centerCell &&
		    (levelMapAt(level, cell) == Terrain::EMPTY ||
		     levelMapAt(level, cell) == Terrain::EMPTY_SP)) {
			level.drop(spd::makeRef<items::Gold>(Random::IntRange(5, 20)), cell);
		}
	}
}

bool RatKingRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* RatKingRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// ---------------------------------------------------------------------------
// Nested CustomTilemaps (:129-257). create()/image() are visual-only; see the
// header note. The examine text is the headless-observable part.
// ---------------------------------------------------------------------------

// Java: @Override public String name(int tileX, int tileY) (:174-184)
// NAME DEVIATION: the parameters are x/y; tileX/tileY would shadow the fields.
RatKingRoom::RatKingRoomDeco::RatKingRoomDeco() {
	textureAsset = Assets::Environment::RAT_KING_ROOM;
}

const char* RatKingRoom::RatKingRoomDeco::name(int x, int y) {
	const int cell = tileX + x + (tileY + y) * dungeonWidth();
	if (dungeonMapAt(cell) == Terrain::CUSTOM_DECO) {
		// custom visual for rat king statue examine
		text_ = messages::Messages::get(staticMessageClass(), "statue_name");
		return text_.c_str();
	} else if (x == 2 && y == 2) {
		text_ = messages::Messages::get(staticMessageClass(), "pillow_name");
		return text_.c_str();
	} else {
		return tiles::CustomTilemap::name(x, y);
	}
}

// Java: @Override public String desc(int tileX, int tileY) (:186-196)
const char* RatKingRoom::RatKingRoomDeco::desc(int x, int y) {
	const int cell = tileX + x + (tileY + y) * dungeonWidth();
	if (dungeonMapAt(cell) == Terrain::CUSTOM_DECO) {
		text_ = messages::Messages::get(staticMessageClass(), "statue_desc");
		return text_.c_str();
	} else if (x == 2 && y == 2) {
		text_ = messages::Messages::get(staticMessageClass(), "pillow_desc");
		return text_.c_str();
	} else {
		return tiles::CustomTilemap::desc(x, y);
	}
}

const char* RatKingRoom::RatKingRoomDeco::javaClassName() const {
	return kDecoName;
}

const messages::MessageClass*
RatKingRoom::RatKingRoomDeco::staticMessageClass() {
	// Java walks RatKingRoomDeco -> CustomTilemap -> Bundlable -> Object;
	// none of those defines message text, so the chain ends at Object.
	static const messages::MessageClass kChain{kDecoName, nullptr};
	return &kChain;
}

RatKingRoom::RatKingStatues::RatKingStatues() {
	textureAsset = Assets::Environment::RAT_KING_ROOM;
}

const char* RatKingRoom::RatKingStatues::javaClassName() const {
	return kStatuesName;
}

RatKingRoom::StatueOverhang::StatueOverhang() {
	textureAsset = Assets::Environment::RAT_KING_ROOM;
}

const char* RatKingRoom::StatueOverhang::javaClassName() const {
	return kOverhangName;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRatKingRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.RatKingRoom",
	RatKingRoom);

// The nested CustomTilemaps are concrete Bundlables too (CustomTilemap
// implements restoreFromBundle/storeInBundle), so the save registry needs
// them under their exact JVM binary names.
const bool kRegisteredRatKingRoomDeco = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$RatKingRoomDeco",
	RatKingRoom::RatKingRoomDeco);

const bool kRegisteredRatKingStatues = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$RatKingStatues",
	RatKingRoom::RatKingStatues);

const bool kRegisteredStatueOverhang = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$StatueOverhang",
	RatKingRoom::StatueOverhang);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
