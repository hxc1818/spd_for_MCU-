// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.AmbitiousImpRoom
// (SPN v4.0.3), implementation. AmbitiousImpRoom.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/AmbitiousImpRoom.h"

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kAmbitiousImpRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom";
const char* const kQuestEntranceName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom$QuestEntrance";
const char* const kWallBannersName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom$WallBanners";
const char* const kEntranceBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom$EntranceBarrier";
const char* const kImpName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp";

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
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

// Java indexes level.passable/map unchecked.
bool passableAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.passable.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: passable[%d], length %d", where, cell,
		                        static_cast<int>(level.passable.size()));
	}
	return level.passable[static_cast<size_t>(cell)] != 0;
}

int32_t mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public int maxWidth() (:44-47) / minWidth (:48-51) /
// maxHeight (:52-55) / minHeight (:56-59)
int AmbitiousImpRoom::maxWidth() const {
	return 9;
}

int AmbitiousImpRoom::minWidth() const {
	return 9;
}

int AmbitiousImpRoom::maxHeight() const {
	return 9;
}

int AmbitiousImpRoom::minHeight() const {
	return 9;
}

// Java: @Override public void paint(Level level) (:50-117)
void AmbitiousImpRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL_DECO);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const Point c = center();

	Painter::set(level, c.x - 2, c.y - 2, Terrain::REGION_DECO);
	Painter::set(level, c.x + 2, c.y - 2, Terrain::REGION_DECO);
	Painter::set(level, c.x - 2, c.y + 2, Terrain::REGION_DECO);
	Painter::set(level, c.x + 2, c.y + 2, Terrain::REGION_DECO);

	Painter::set(level, c.x - 3, c.y - 3, Terrain::WALL_DECO);
	Painter::set(level, c.x + 3, c.y - 3, Terrain::WALL_DECO);
	Painter::set(level, c.x - 3, c.y + 3, Terrain::WALL_DECO);
	Painter::set(level, c.x + 3, c.y + 3, Terrain::WALL_DECO);

	const spd::Ref<Door> entranceDoor = entrance();
	if (!entranceDoor) {
		spd::throwJavaException(
			"NullPointerException",
			"AmbitiousImpRoom::paint: entrance() is null");
	}
	const spd::Ref<actors::mobs::Mob> npc =
		newMobFromRegistry(kImpName, "AmbitiousImpRoom::paint");
	npc->pos = level.pointToCell(c);

	if (entranceDoor->x == left || entranceDoor->x == right) {
		npc->pos += Random::IntRange(-1, 1) * level.width();
		npc->pos += entranceDoor->x == left ? -2 : 2;
	} else if (entranceDoor->y == top || entranceDoor->y == bottom) {
		npc->pos += Random::IntRange(-1, 1);
		npc->pos += level.width() * (entranceDoor->y == top ? -2 : 2);
	}
	level.mobs.add(npc);

	Painter::drawInside(level, *this, *entranceDoor, 1, Terrain::EMPTY);
	entranceDoor->set(Door::Type::REGULAR);

	Painter::fill(level, left + 1, top + 3, 7, 3, Terrain::CUSTOM_DECO_EMPTY);
	Painter::fill(level, left + 3, top + 1, 3, 7, Terrain::CUSTOM_DECO_EMPTY);

	// Java: Carpet carpet = new Carpet(); carpet.setRect(...);
	//       level.customTiles.add(carpet); (twice) -- SKIPPED: Carpet is a
	// pure visual and tiles.custom.Carpet is not ported.

	const spd::Ref<QuestEntrance> vis = spd::makeRef<QuestEntrance>();
	vis->pos(c.x - 2, c.y - 2);
	level.customTiles.add(vis);

	const spd::Ref<EntranceBarrier> vis2 = spd::makeRef<EntranceBarrier>();
	vis2->pos(c.x - 1, c.y - 1);
	level.customTiles.add(vis2);

	const spd::Ref<WallBanners> vis3 = spd::makeRef<WallBanners>();
	vis3->pos(left + 1, top);
	level.customTerrain.add(vis3);

	const int entrancePos = level.pointToCell(c);

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrancePos, features::LevelTransition::Type::BRANCH_EXIT,
		Dungeon::depth, Dungeon::branch + 1,
		features::LevelTransition::Type::BRANCH_ENTRANCE));
	Painter::set(level, entrancePos, Terrain::EXIT);
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l) (:119-122)
bool AmbitiousImpRoom::canPlaceCharacter(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:124-127)
bool AmbitiousImpRoom::canPlaceItem(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

// Java: @Override public boolean canPlaceTrap(Point p) (:129-132)
bool AmbitiousImpRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:134-137)
bool AmbitiousImpRoom::canPlaceGrass(const Point& p) const {
	return Point::distance(p, center()) >= 5;
}

// Java: @Override public boolean canPlaceWater(Point p) (:139-142)
bool AmbitiousImpRoom::canPlaceWater(const Point& p) const {
	return Point::distance(p, center()) >= 5;
}

const char* AmbitiousImpRoom::javaClassName() const {
	return kAmbitiousImpRoomName;
}

// ---------------------------------------------------------------------------
// QuestEntrance (:144-181)
// ---------------------------------------------------------------------------

// Java's instance initializer (:146-150): texture = CITY_QUEST;
// tileW = tileH = 5.
AmbitiousImpRoom::QuestEntrance::QuestEntrance() {
	// Java: texture = Assets.Environment.CITY_QUEST.
	texture =
	    watabou::noosa::Texture::get(Assets::Environment::CITY_QUEST);
	tileW = 5;
	tileH = 5;
}

// Java: @Override public Tilemap create() (:156-160). The Java field
// TEX_WIDTH = 256 is the full width of the city quest sheet.
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
AmbitiousImpRoom::QuestEntrance::create() {
	const int TEX_WIDTH = 256;
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
	    CustomTilemap::create();
	v->map(mapSimpleImage(0, 0, TEX_WIDTH), 5);
	return v;
}

const char* AmbitiousImpRoom::QuestEntrance::name(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "name");
	static const messages::MessageClass kChain{kQuestEntranceName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "name");
	return kText.c_str();
}

const char* AmbitiousImpRoom::QuestEntrance::desc(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "desc");
	static const messages::MessageClass kChain{kQuestEntranceName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "desc");
	return kText.c_str();
}

spd::Ref<spd::game::com::watabou::noosa::Image>
AmbitiousImpRoom::QuestEntrance::image(int x, int y) {
	// Java: no custom image-msg for corner tiles (:172-180)
	if ((x == 0 || x == tileW - 1) && (y == 0 || y == tileH - 1)) {
		return nullptr;
	}
	return CustomTilemap::image(x, y);
}

const char* AmbitiousImpRoom::QuestEntrance::javaClassName() const {
	return kQuestEntranceName;
}

// ---------------------------------------------------------------------------
// WallBanners (:183-244)
// ---------------------------------------------------------------------------

// Java's instance initializer (:185-189): texture = CITY_QUEST;
// tileW = 7; tileH = 3.
AmbitiousImpRoom::WallBanners::WallBanners() {
	// Java: texture = Assets.Environment.CITY_QUEST.
	texture =
	    watabou::noosa::Texture::get(Assets::Environment::CITY_QUEST);
	tileW = 7;
	tileH = 3;
}

// Java: @Override public void pos(int pos) { super.pos(pos); } (:195-198)
void AmbitiousImpRoom::WallBanners::pos(int cell) {
	CustomTilemap::pos(cell);
}

// Java: @Override public Tilemap create() (:200-238).
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
AmbitiousImpRoom::WallBanners::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
	    CustomTilemap::create();

	const int BANNER_1 = 80;
	const int BANNER__BOTTOM = 82;
	// Java declares BANNER_2 = 81 but never uses it.

	std::vector<int32_t> data(static_cast<size_t>(tileW) *
	                          static_cast<size_t>(tileH),
	                          0);
	// up to five banners, which we place unless there's a door
	int cell = tileX + Dungeon::level->width() * tileY;

	if (!passableAt(*Dungeon::level, cell + 1, "WallBanners::create")) {
		data[1] = BANNER_1 + Random::Int(2);
		data[1 + static_cast<size_t>(tileW)] = BANNER__BOTTOM;
	}

	if (!passableAt(*Dungeon::level, cell + 3, "WallBanners::create")) {
		data[3] = BANNER_1 + Random::Int(2);
		if (mapAt(*Dungeon::level, cell + 3 + Dungeon::level->width(),
		          "WallBanners::create") != Terrain::PEDESTAL) {
			data[3 + static_cast<size_t>(tileW)] = BANNER__BOTTOM;
		}
	}

	if (!passableAt(*Dungeon::level, cell + 5, "WallBanners::create")) {
		data[5] = BANNER_1 + Random::Int(2);
		data[5 + static_cast<size_t>(tileW)] = BANNER__BOTTOM;
	}

	cell += Dungeon::level->width();

	if (!passableAt(*Dungeon::level, cell, "WallBanners::create")) {
		data[7] = BANNER_1 + Random::Int(2);
		data[7 + static_cast<size_t>(tileW)] = BANNER__BOTTOM;
	}

	if (!passableAt(*Dungeon::level, cell + 6, "WallBanners::create")) {
		data[13] = BANNER_1 + Random::Int(2);
		data[13 + static_cast<size_t>(tileW)] = BANNER__BOTTOM;
	}

	// Java: v.map(data, tileW); return v;
	v->map(data, tileW);
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) { return null; }
// (:240-243)
spd::Ref<spd::game::com::watabou::noosa::Image>
AmbitiousImpRoom::WallBanners::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

const char* AmbitiousImpRoom::WallBanners::javaClassName() const {
	return kWallBannersName;
}

// ---------------------------------------------------------------------------
// EntranceBarrier (:246-282)
// ---------------------------------------------------------------------------

// Java's instance initializer (:248-252): texture = CITY_QUEST;
// tileW = tileH = 3.
AmbitiousImpRoom::EntranceBarrier::EntranceBarrier() {
	// Java: texture = Assets.Environment.CITY_QUEST.
	texture =
	    watabou::noosa::Texture::get(Assets::Environment::CITY_QUEST);
	tileW = 3;
	tileH = 3;
}

// Java: @Override public Image image(int tileX, int tileY) { return null; }
// (:278-281)
spd::Ref<spd::game::com::watabou::noosa::Image>
AmbitiousImpRoom::EntranceBarrier::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

const char* AmbitiousImpRoom::EntranceBarrier::javaClassName() const {
	return kEntranceBarrierName;
}

// Java's create() override (:255-276) builds a Tilemap whose update() pulses
// alpha from Game.timeTotal. The inherited create() draws the same tiles
// statically; the pulse is visual-only and stays a documented difference.

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredAmbitiousImpRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		AmbitiousImpRoom);

const bool kRegisteredAmbitiousImpQuestEntrance = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom$QuestEntrance",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		AmbitiousImpRoom::QuestEntrance);

const bool kRegisteredAmbitiousImpWallBanners = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom$WallBanners",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		AmbitiousImpRoom::WallBanners);

const bool kRegisteredAmbitiousImpEntranceBarrier = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"AmbitiousImpRoom$EntranceBarrier",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		AmbitiousImpRoom::EntranceBarrier);

}  // namespace
