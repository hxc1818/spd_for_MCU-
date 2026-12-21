// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel (SPN v4.0.3).
// See LastLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/LastLevel.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::noosa::Tilemap;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kAmulet =
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet";

// Messages.get(HallsLevel.class, key): the chain Java walks on a miss
// (HallsLevel -> RegularLevel -> Level -> Object).
const messages::MessageClass* hallsLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kHallsLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel",
		&kRegularLevelClass};
	return &kHallsLevelClass;
}

// Bounds-checked boolean[] read (Java AIOOBE instead of C++ UB).
bool boolAt(const BoolArray& a, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: boolean index %d, length %d", where, cell,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(cell)] != 0;
}

// Java indexes int[] unchecked and throws ArrayIndexOutOfBoundsException;
// std::vector would be undefined behaviour.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// DungeonTileSheet.tileVariance is a byte[]: Java indexes it unchecked.
int8_t tileVarianceAt(int32_t cell, const char* where) {
	const std::vector<int8_t>& variance =
		tiles::DungeonTileSheet::tileVariance;
	if (cell < 0 || static_cast<size_t>(cell) >= variance.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: tileVariance index %d, length %d", where,
		                        cell, static_cast<int>(variance.size()));
	}
	return variance[static_cast<size_t>(cell)];
}

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here: tools/gen_class_registry.py recognises registrations
// by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel", LastLevel);

}  // namespace

// Java: the instance initializer (:47-52)
LastLevel::LastLevel() {
	color1 = 0x801500;
	color2 = 0xa68521;

	// Java: viewDistance = Math.min(4, viewDistance);
	viewDistance = spd::Math::min(static_cast<int32_t>(4), viewDistance);
}

const char* LastLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel";
}

// Java: @Override public void playLevelMusic() (:54-61)
void LastLevel::playLevelMusic() {
	if (Statistics::amuletObtained) {
		Music::instance().end();
	} else {
		Music::instance().play(Assets::Music::THEME_FINALE, true);
	}
}

// Java: @Override public String tilesTex() (:63-66)
const char* LastLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_HALLS.
	return nullptr;
}

// Java: @Override public String waterTex() (:68-71)
const char* LastLevel::waterTex() const {
	// unported: Assets.Environment.WATER_HALLS.
	return nullptr;
}

// Java: @Override public void buildFlagMaps() (:73-83)
void LastLevel::buildFlagMaps() {
	Level::buildFlagMaps();
	for (int32_t i = 0; i < length(); i++) {
		// chasms and tiles below the entrance are always wall
		if (boolAt(pit, i, "LastLevel::buildFlagMaps") ||
		    i > (height() - ROOM_TOP + 2) * width()) {
			passable[static_cast<size_t>(i)] = 0;
			avoid[static_cast<size_t>(i)] = 0;
			solid[static_cast<size_t>(i)] = 1;
		}
	}
}

// Java: @Override public void cleanWalls() (:85-96)
void LastLevel::cleanWalls() {
	Level::cleanWalls();
	for (int32_t i = (height() - ROOM_TOP + 2) * width(); i < length(); i++) {
		// tiles in lower area are always either seen already or not
		// discoverable
		if (i % width() < 4 || i % width() > 12 || i >= (length() - width())) {
			discoverable[static_cast<size_t>(i)] = 0;
		} else {
			visited[static_cast<size_t>(i)] = 1;
		}
	}
}

// Java: @Override public void updateCellFlags(int cell) (:98-115)
void LastLevel::updateCellFlags(int cell) {
	Level::updateCellFlags(cell);
	// chasms and tiles below the entrance are always wall
	if (boolAt(pit, cell, "LastLevel::updateCellFlags") ||
	    cell > (height() - ROOM_TOP + 2) * width()) {
		passable[static_cast<size_t>(cell)] = 0;
		avoid[static_cast<size_t>(cell)] = 0;
		solid[static_cast<size_t>(cell)] = 1;
	}
	// lower tiles also aren't discoverable or always visited
	if (cell > (height() - ROOM_TOP + 1) * width()) {
		if (cell % width() < 4 || cell % width() > 12 ||
		    cell >= (length() - width())) {
			discoverable[static_cast<size_t>(cell)] = 0;
		} else {
			visited[static_cast<size_t>(cell)] = 1;
		}
	}
}

// Java: @Override protected boolean build() (:122-172)
bool LastLevel::build() {
	setSize(16, 64);
	std::fill(map.begin(), map.end(), Terrain::CHASM);

	const int32_t mid = width() / 2;

	painters::Painter::fill(*this, 0, height() - 1, width(), 1, Terrain::WALL);
	painters::Painter::fill(*this, mid - 1, 10, 3, (height() - 11),
	                        Terrain::EMPTY);
	painters::Painter::fill(*this, mid - 2, height() - 3, 5, 1, Terrain::EMPTY);
	painters::Painter::fill(*this, mid - 3, height() - 2, 7, 1, Terrain::EMPTY);

	const int32_t entranceCell = (height() - ROOM_TOP) * width() + mid;
	painters::Painter::fill(*this, 0, height() - ROOM_TOP, width(), 2,
	                        Terrain::WALL);
	map[static_cast<size_t>(entranceCell)] = Terrain::ENTRANCE;
	map[static_cast<size_t>(entranceCell + width())] = Terrain::ENTRANCE;
	const spd::Ref<features::LevelTransition> entry =
		spd::makeRef<features::LevelTransition>(
			*this, entranceCell,
			features::LevelTransition::Type::REGULAR_ENTRANCE);
	entry->left--;
	entry->right++;
	entry->bottom += 2;
	transitions.add(entry);
	painters::Painter::fill(*this, 0, height() - ROOM_TOP + 2, width(), 8,
	                        Terrain::EMPTY);
	painters::Painter::fill(*this, mid - 1, height() - ROOM_TOP + 2, 3, 1,
	                        Terrain::ENTRANCE);

	for (int32_t i = 0; i < length(); i++) {
		if (map[static_cast<size_t>(i)] == Terrain::EMPTY &&
		    Random::Int(5) == 0) {
			map[static_cast<size_t>(i)] = Terrain::EMPTY_DECO;
		}
	}

	painters::Painter::fill(*this, mid - 2, 9, 5, 7, Terrain::EMPTY);
	painters::Painter::fill(*this, mid - 3, 10, 7, 5, Terrain::EMPTY);

	feeling = Feeling::NONE;
	viewDistance = 4;

	// Java (:159-169): the custom tilemaps of the final hall.
	spd::Ref<tiles::CustomTilemap> vis = spd::makeRef<CustomFloor>();
	vis->setRect(5, 0, 7, height() - ROOM_TOP);
	customTiles.add(vis);

	vis = spd::makeRef<CenterPieceVisuals>();
	vis->pos(0, height() - ROOM_TOP);
	customTiles.add(vis);

	vis = spd::makeRef<CenterPieceWalls>();
	vis->pos(0, height() - ROOM_TOP - 1);
	customWalls.add(vis);

	return true;
}

// Java: @Override public Mob createMob() (:174-177) -- null.
spd::Ref<actors::mobs::Mob> LastLevel::createMob() { return nullptr; }

// Java: @Override protected void createMobs() (:179-181) -- empty.
void LastLevel::createMobs() {}

// Java: public Actor addRespawner() (:183-185) -- null.
spd::Ref<actors::Actor> LastLevel::addRespawner() { return nullptr; }

// Java: @Override protected void createItems() (:187-190)
void LastLevel::createItems() {
	// Java: drop( new Amulet(), AMULET_POS );
	//
	// Amulet is being ported in parallel (w27a-boss-rewards), so it is resolved
	// through the save registry by its dotted name instead of including its
	// header. A missing registry entry is refused loudly; a registry stub for
	// an unported class aborts inside its own factory with the class name.
	spd::Class* const cls = spd::findClass(kAmulet);
	if (cls == nullptr || cls->factory == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"LastLevel::createItems(): %s is not ported yet, so the Amulet "
			"cannot be dropped (w27a-boss-rewards owns the port)",
			kAmulet);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LastLevel::createItems(): registry factory for %s returned null",
			kAmulet);
	}
	if (std::strcmp(raw->javaClassName(), kAmulet) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"LastLevel::createItems(): registry entry %s constructed %s",
			kAmulet, raw->javaClassName());
	}
	// The cast is the Java `(Amulet)` unchecked cast, valid because the
	// registry entry above constructed exactly that class (an Item).
	drop(spd::Ref<items::Item>(static_cast<items::Item*>(raw)), AMULET_POS);
}

// Java: @Override public int randomRespawnCell( Char ch ) (:192-209)
int LastLevel::randomRespawnCell(actors::Char* ch) {
	std::vector<int32_t> candidates;
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int32_t cell = entrance() + i;
		if (boolAt(passable, cell, "LastLevel::randomRespawnCell") &&
		    actors::Actor::findChar(cell) == nullptr &&
		    (!actors::Char::hasProp(ch, actors::Char::Property::LARGE) ||
		     boolAt(openSpace, cell,
		            "LastLevel::randomRespawnCell(openSpace)"))) {
			candidates.push_back(cell);
		}
	}

	if (candidates.empty()) {
		return -1;
	}
	return *Random::element(candidates);
}

// Java: @Override public String tileName(int tile) (:211-229)
spd::String LastLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(hallsLevelMessageClass(), "water_name");
	case Terrain::GRASS:
		return messages::Messages::get(hallsLevelMessageClass(), "grass_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "statue_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:231-247)
spd::String LastLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(hallsLevelMessageClass(), "water_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "statue_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// ---------------------------------------------------------------------------
// CustomFloor (:256-325)
// ---------------------------------------------------------------------------

// Java's instance initializer (:258-260): texture = HALLS_SP (tileW/tileH are
// set later by build()'s setRect(5, 0, 7, height - ROOM_TOP)).
LastLevel::CustomFloor::CustomFloor() {
	// TODO(Assets.Environment.HALLS_SP): Assets is not ported, so the halls
	// tile texture cannot be loaded. `texture` keeps its null default and
	// CustomTilemap::create() refuses loudly if it is reached.
}

// Java: private static final int[] CANDLES (:262-270), 7 columns by 7 rows.
const std::vector<int32_t> LastLevel::CustomFloor::CANDLES = {
	-1, 42, 46, 46, 46, 43, -1,
	42, 46, 46, 46, 46, 46, 43,
	46, 46, 45, 19, 44, 46, 46,
	46, 46, 19, 19, 19, 46, 46,
	46, 46, 43, 19, 42, 46, 46,
	44, 46, 46, 19, 46, 46, 45,
	-1, 44, 45, 19, 44, 45, -1};

const char* LastLevel::CustomFloor::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$"
	       "CustomFloor";
}

// Java: @Override public Tilemap create() (:272-323)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
LastLevel::CustomFloor::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture; the
	// call is kept so the refusal names the real site.
	spd::Ref<Tilemap> v = CustomTilemap::create();
	if (v == nullptr) {
		return nullptr;
	}

	Level& level = levelOrThrow("LastLevel$CustomFloor::create");
	const int candlesStart = LastLevel::AMULET_POS - 3 - 3 * level.width();

	int cell = tileX + tileY * level.width();
	const std::vector<int32_t>& map = level.map;
	std::vector<int32_t> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);

	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		if (i % tileW == 0) {
			cell = tileX + (tileY + i / tileW) * level.width();
		}
		if (cell == candlesStart) {
			for (const int32_t candle : CANDLES) {
				if (javaGet(data, i, "CustomFloor::create") == 0) {
					javaSet(data, i, candle, "CustomFloor::create");
				}

				if (javaGet(data, i, "CustomFloor::create") == 46 &&
				    tileVarianceAt(cell, "CustomFloor::create") >= 50) {
					javaSet(data, i,
					        javaGet(data, i, "CustomFloor::create") + 1,
					        "CustomFloor::create");
				}

				if (Statistics::amuletObtained &&
				    javaGet(data, i, "CustomFloor::create") > 40) {
					javaSet(data, i,
					        javaGet(data, i, "CustomFloor::create") + 8,
					        "CustomFloor::create");
				}

				if (javaGet(map, cell, "CustomFloor::create") !=
				        Terrain::CHASM &&
				    javaGet(map, cell + level.width(), "CustomFloor::create") ==
				        Terrain::CHASM) {
					javaSet(data, i + tileW, 6, "CustomFloor::create");
				}

				i++;
				cell++;
				if (i % tileW == 0) {
					cell = tileX + (tileY + i / tileW) * level.width();
				}
			}
		}
		if (javaGet(map, cell, "CustomFloor::create") ==
		    Terrain::EMPTY_DECO) {
			if (Statistics::amuletObtained) {
				javaSet(data, i, 31, "CustomFloor::create");
			} else {
				javaSet(data, i, 27, "CustomFloor::create");
			}
		} else if (javaGet(map, cell, "CustomFloor::create") ==
		           Terrain::EMPTY) {
			javaSet(data, i, 19, "CustomFloor::create");
		} else if (javaGet(data, i, "CustomFloor::create") == 0) {
			javaSet(data, i, -1, "CustomFloor::create");
		}
		cell++;
	}
	v->map(data, tileW);
	return v;
}

// ---------------------------------------------------------------------------
// CenterPieceVisuals (:327-355)
// ---------------------------------------------------------------------------

// Java's instance initializer (:329-334):
//   texture = Assets.Environment.HALLS_SP; tileW = 16; tileH = 10;
LastLevel::CenterPieceVisuals::CenterPieceVisuals() {
	// TODO(Assets.Environment.HALLS_SP): see CustomFloor.
	tileW = 16;
	tileH = 10;
}

// Java: private static final int[] map (:336-347), 16 columns by 10 rows.
const std::vector<int32_t> LastLevel::CenterPieceVisuals::map = {
	-1, -1, -1, -1, -1, -1, -1, -1, 19, -1, -1, -1, -1, -1, -1, -1,
	0,  0,  0,  0,  8,  9,  10, 11, 19, 11, 12, 13, 14, 0,  0,  0,
	0,  0,  0,  0,  16, 17, 18, 31, 19, 31, 20, 21, 22, 0,  0,  0,
	0,  0,  0,  0,  24, 25, 26, 19, 19, 19, 28, 29, 30, 0,  0,  0,
	0,  0,  0,  0,  24, 25, 26, 19, 19, 19, 28, 29, 30, 0,  0,  0,
	0,  0,  0,  0,  24, 25, 26, 19, 19, 19, 28, 29, 30, 0,  0,  0,
	0,  0,  0,  0,  24, 25, 34, 35, 35, 35, 34, 29, 30, 0,  0,  0,
	0,  0,  0,  0,  40, 41, 36, 36, 36, 36, 36, 40, 41, 0,  0,  0,
	0,  0,  0,  0,  48, 49, 36, 36, 36, 36, 36, 48, 49, 0,  0,  0,
	0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0};

const char* LastLevel::CenterPieceVisuals::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$"
	       "CenterPieceVisuals";
}

// Java: @Override public Tilemap create() (:349-354)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
LastLevel::CenterPieceVisuals::create() {
	spd::Ref<Tilemap> v = CustomTilemap::create();
	if (v != nullptr) {
		v->map(map, tileW);
	}
	return v;
}

// ---------------------------------------------------------------------------
// CenterPieceWalls (:357-384)
// ---------------------------------------------------------------------------

// Java's instance initializer (:359-364):
//   texture = Assets.Environment.HALLS_SP; tileW = 16; tileH = 9;
LastLevel::CenterPieceWalls::CenterPieceWalls() {
	// TODO(Assets.Environment.HALLS_SP): see CustomFloor.
	tileW = 16;
	tileH = 9;
}

// Java: private static final int[] map (:366-376), 16 columns by 9 rows.
const std::vector<int32_t> LastLevel::CenterPieceWalls::map = {
	4,  4,  4,  4,  4,  4,  4,  5,  7,  3,  4,  4,  4,  4,  4,  4,
	0,  0,  0,  0,  0,  0,  0,  1,  15, 2,  0,  0,  0,  0,  0,  0,
	-1, -1, -1, -1, -1, -1, -1, -1, 23, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, 32, 33, -1, -1, -1, -1, -1, 32, 33, -1, -1, -1,
	-1, -1, -1, -1, 40, 41, -1, -1, -1, -1, -1, 40, 41, -1, -1, -1};

const char* LastLevel::CenterPieceWalls::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$"
	       "CenterPieceWalls";
}

// Java: @Override public Tilemap create() (:378-383)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
LastLevel::CenterPieceWalls::create() {
	spd::Ref<Tilemap> v = CustomTilemap::create();
	if (v != nullptr) {
		v->map(map, tileW);
	}
	return v;
}

// The generated registry drops its unportedClass() stubs for these names once
// these registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCustomFloor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$CustomFloor",
	LastLevel::CustomFloor);

const bool kRegisteredCenterPieceVisuals = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$"
	"CenterPieceVisuals",
	LastLevel::CenterPieceVisuals);

const bool kRegisteredCenterPieceWalls = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$"
	"CenterPieceWalls",
	LastLevel::CenterPieceWalls);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
