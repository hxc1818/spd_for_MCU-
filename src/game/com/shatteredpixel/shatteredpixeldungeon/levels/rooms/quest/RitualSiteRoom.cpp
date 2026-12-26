// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.RitualSiteRoom
// (SPN v4.0.3), implementation. RitualSiteRoom.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/RitualSiteRoom.h"

#include <array>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CeremonialCandle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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

const char* const kRitualSiteRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom";
const char* const kRitualMarkerName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom$RitualMarker";
const char* const kTableName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom$Table";

// Java indexes validTopRowCells[...] unchecked.
bool& validAt(std::array<bool, 10>& cells, int index, const char* where) {
	if (index < 0 || index >= static_cast<int>(cells.size())) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: validTopRowCells[%d], length %d", where,
		                        index, static_cast<int>(cells.size()));
	}
	return cells[static_cast<size_t>(index)];
}

}  // namespace

// StandardRoom's single sizeCat draw with its own default {1,0,0} table --
// this room does not override sizeCatProbs(), exactly like Java.
RitualSiteRoom::RitualSiteRoom() : StandardRoom() {}

// Java: @Override public int minWidth() (:42-45) / minHeight() (:47-50)
int RitualSiteRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 10);
}

int RitualSiteRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 10);
}

// Java: public void paint(Level level) (:52-132)
void RitualSiteRoom::paint(Level& level) {
	for (const spd::Ref<Door>& door : connected.values()) {
		if (!door) {
			spd::throwJavaException(
				"NullPointerException",
				"RitualSiteRoom::paint: connected room has no Door");
		}
		door->set(Door::Type::REGULAR);
	}

	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	std::array<bool, 10> validTopRowCells;
	validTopRowCells.fill(true);
	// set wall tiles to false
	validTopRowCells[0] = validTopRowCells[3] = validTopRowCells[6] =
		validTopRowCells[9] = false;
	for (const spd::Ref<Door>& d : connected.values()) {
		if (d->y == top) {
			validAt(validTopRowCells, d->x - left, "RitualSiteRoom::paint") =
				false;
		} else if (d->y <= top + 2) {
			if (d->x == left) {
				validAt(validTopRowCells, 1, "RitualSiteRoom::paint") = false;
			} else {
				validAt(validTopRowCells, 8, "RitualSiteRoom::paint") = false;
			}
		}
	}

	Point topRow(left, top);
	int cageRow = Random::Int(2);

	for (int i = left; i < right; i += 3) {
		topRow.x = i;
		Painter::drawInside(level, *this, topRow, 2, Terrain::WALL);

		// rare case of two doors (one side one top), just continue
		if (!validAt(validTopRowCells, topRow.x + 1 - left,
		             "RitualSiteRoom::paint") &&
		    !validAt(validTopRowCells, topRow.x + 2 - left,
		             "RitualSiteRoom::paint")) {
			continue;
		}

		if (!validAt(validTopRowCells, topRow.x + 2 - left,
		             "RitualSiteRoom::paint")) {
			topRow.x += 1;
		} else if (!validAt(validTopRowCells, topRow.x + 1 - left,
		                    "RitualSiteRoom::paint")) {
			topRow.x += 2;
		} else {
			topRow.x += Random::IntRange(1, 2);
		}

		validAt(validTopRowCells, topRow.x - left,
		        "RitualSiteRoom::paint") = false;
		if (cageRow == 0) {
			Painter::drawInside(level, *this, topRow, 2,
			                    Terrain::REGION_DECO);
		} else {
			Painter::drawInside(level, *this, topRow, 2,
			                    Terrain::CUSTOM_DECO);
			const spd::Ref<Table> table = spd::makeRef<Table>();
			table->pos(topRow.x, topRow.y + 1);
			level.customTerrain.add(table);
		}
		cageRow--;
	}

	// if there are any spare valid top row cells, stick a cage in one of them
	int tries = 100;
	do {
		const int i = Random::IntRange(1, 9);
		if (validAt(validTopRowCells, i, "RitualSiteRoom::paint")) {
			topRow.x = left + i;
			Painter::drawInside(level, *this, topRow, 1, Terrain::REGION_DECO);
			tries = 0;
		}
	} while (tries-- > 0);

	const spd::Ref<RitualMarker> vis = spd::makeRef<RitualMarker>();
	Point c = center();
	c.y++;
	vis->pos(c.x - 2, c.y - 2);

	level.customTiles.add(vis);

	Painter::fill(level, c.x - 1, c.y - 1, 3, 3, Terrain::CUSTOM_DECO_EMPTY);

	level.addItemToSpawn(spd::makeRef<items::quest::CeremonialCandle>());
	level.addItemToSpawn(spd::makeRef<items::quest::CeremonialCandle>());
	level.addItemToSpawn(spd::makeRef<items::quest::CeremonialCandle>());
	level.addItemToSpawn(spd::makeRef<items::quest::CeremonialCandle>());

	items::quest::CeremonialCandle::ritualPos = c.x + (level.width() * c.y);
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:134-137)
bool RitualSiteRoom::canPlaceItem(const Point& p, Level& l) const {
	return Room::canPlaceItem(p, l) &&
	       l.distance(items::quest::CeremonialCandle::ritualPos,
	                  l.pointToCell(p)) >= 2;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:139-142)
bool RitualSiteRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return Room::canPlaceCharacter(p, l) &&
	       l.distance(items::quest::CeremonialCandle::ritualPos,
	                  l.pointToCell(p)) >= 2;
}

// Java: @Override public boolean canConnect(Point p) (:144-151)
bool RitualSiteRoom::canConnect(const Point& p) const {
	// wall is placed here
	if (p.y == top && (p.x == left + 3 || p.x == left + 6)) {
		return false;
	}
	return Room::canConnect(p);
}

const char* RitualSiteRoom::javaClassName() const {
	return kRitualSiteRoomName;
}

// ---------------------------------------------------------------------------
// RitualMarker (:153-198)
// ---------------------------------------------------------------------------

// Java's instance initializer (:155-160): texture = PRISON_QUEST;
// tileW = tileH = 5.
RitualSiteRoom::RitualMarker::RitualMarker() {
	textureAsset = Assets::Environment::PRISON_QUEST;
	tileW = 5;
	tileH = 5;
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:188-197)
void RitualSiteRoom::RitualMarker::restoreFromBundle(spd::Bundle& bundle) {
	CustomTilemap::restoreFromBundle(bundle);

	if (tileW == 3) {
		tileW = 5;
		tileH = 5;
		tileX -= 1;
		tileY -= 1;
	}
}

// Java: @Override public Image image(int tileX, int tileY) (:170-176)
spd::Ref<spd::game::com::watabou::noosa::Image>
RitualSiteRoom::RitualMarker::image(int x, int y) {
	if (x == 0 || y == 0 || x == tileW - 1 || y == tileH - 1) {
		return nullptr;
	}
	return CustomTilemap::image(x, y);
}

const char* RitualSiteRoom::RitualMarker::name(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "name");
	static const messages::MessageClass kChain{kRitualMarkerName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "name");
	return kText.c_str();
}

const char* RitualSiteRoom::RitualMarker::desc(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "desc");
	static const messages::MessageClass kChain{kRitualMarkerName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "desc");
	return kText.c_str();
}

const char* RitualSiteRoom::RitualMarker::javaClassName() const {
	return kRitualMarkerName;
}

// ---------------------------------------------------------------------------
// Table (:200-228)
// ---------------------------------------------------------------------------

// Java's instance initializer (:202-207): texture = PRISON_QUEST;
// tileW = 1; tileH = 2.
RitualSiteRoom::Table::Table() {
	textureAsset = Assets::Environment::PRISON_QUEST;
	tileW = 1;
	tileH = 2;
}

const char* RitualSiteRoom::Table::name(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "name");
	static const messages::MessageClass kChain{kTableName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "name");
	return kText.c_str();
}

const char* RitualSiteRoom::Table::desc(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(this, "desc");
	static const messages::MessageClass kChain{kTableName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "desc");
	return kText.c_str();
}

const char* RitualSiteRoom::Table::javaClassName() const {
	return kTableName;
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

const bool kRegisteredRitualSiteRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		RitualSiteRoom);

const bool kRegisteredRitualMarker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom$RitualMarker",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		RitualSiteRoom::RitualMarker);

const bool kRegisteredTable = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom$Table",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		RitualSiteRoom::Table);

}  // namespace
