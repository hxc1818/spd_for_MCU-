// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultManyScansRoom (SPN v4.0.3). See VaultManyScansRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultManyScansRoom.h"

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {
namespace treasure {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

void VaultManyScansRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	std::vector<int> corners;
	const int w = level.width();
	const Point c = center();
	corners.push_back(left + 1 + w * (top + 1));
	corners.push_back(c.x + w * (top + 1));
	corners.push_back(right - 1 + w * (top + 1));
	corners.push_back(left + 1 + w * (c.y));
	// skip center
	corners.push_back(right - 1 + w * (c.y));
	corners.push_back(left + 1 + w * (bottom - 1));
	corners.push_back(c.x + w * (bottom - 1));
	corners.push_back(right - 1 + w * (bottom - 1));

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultManyScansRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	for (const int cell : corners) {
		if (level.trueDistance(cell, level.pointToCell(*entranceDoor)) >= 2) {
			// UNPORTED: VaultSentry sentry = new VaultSentry(); (Wave 33A)
			//   sentry.pos = cell; scanLength = 7; scanWidth = 70;
			//   scanDirs = {{c.x + w*c.y}}; level.mobs.add(sentry);
		}
	}

	Painter::set(level, c, Terrain::PEDESTAL);

	// UNPORTED: the treasure drops (:76-81). See the header.
	spd::javaLog(
		"VaultManyScansRoom::paint(): UNPORTED sentries and treasure drops "
		"(VaultSentry + VaultLevel loot + Level::drop); terrain painted only");

	// Java: level.addItemToSpawn(new PotionOfInvisibility()) (:83) -- the
	// potion class is ported, so the spawn list entry is real.
	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfInvisibility>());
}

const char* VaultManyScansRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultManyScansRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultManyScansRoom",
	VaultManyScansRoom);

}  // namespace

}  // namespace treasure
}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
