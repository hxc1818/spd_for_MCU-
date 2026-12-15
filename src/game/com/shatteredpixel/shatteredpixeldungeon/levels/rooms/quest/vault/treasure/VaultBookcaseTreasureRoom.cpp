// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultBookcaseTreasureRoom (SPN v4.0.3). See VaultBookcaseTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultBookcaseTreasureRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/watabou/utils/GameMath.h"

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

using spd::game::com::watabou::utils::GameMath;

using painters::Painter;

void VaultBookcaseTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultBookcaseTreasureRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	int firstItem;
	int secondItem;

	if (entranceDoor->x == left || entranceDoor->x == right) {
		// Java: (int)GameMath.gate(top+1, entrance.y-2, bottom-5)
		const int bookTop = static_cast<int>(GameMath::gate(
			static_cast<float>(top + 1), static_cast<float>(entranceDoor->y - 2),
			static_cast<float>(bottom - 5)));
		Painter::fill(level, left + 1, bookTop, 9, 5, Terrain::BOOKSHELF);
		Painter::fill(level, left + 2, bookTop + 1, 3, 3, Terrain::EMPTY_SP);
		Painter::fill(level, left + 6, bookTop + 1, 3, 3, Terrain::EMPTY_SP);
		if (entranceDoor->x == left) {
			firstItem = (left + 3) + level.width() * (bookTop + 2);
			secondItem = (right - 3) + level.width() * (bookTop + 2);
		} else {
			firstItem = (right - 3) + level.width() * (bookTop + 2);
			secondItem = (left + 3) + level.width() * (bookTop + 2);
		}
	} else {
		// Java: (int)GameMath.gate(left+1, entrance.x-2, right-5)
		const int bookLeft = static_cast<int>(GameMath::gate(
			static_cast<float>(left + 1), static_cast<float>(entranceDoor->x - 2),
			static_cast<float>(right - 5)));
		Painter::fill(level, bookLeft, top + 1, 5, 9, Terrain::BOOKSHELF);
		Painter::fill(level, bookLeft + 1, top + 2, 3, 3, Terrain::EMPTY_SP);
		Painter::fill(level, bookLeft + 1, top + 6, 3, 3, Terrain::EMPTY_SP);
		if (entranceDoor->y == top) {
			firstItem = (bookLeft + 2) + level.width() * (top + 3);
			secondItem = (bookLeft + 2) + level.width() * (bottom - 3);
		} else {
			firstItem = (bookLeft + 2) + level.width() * (bottom - 3);
			secondItem = (bookLeft + 2) + level.width() * (top + 3);
		}
	}

	Painter::set(level, firstItem, Terrain::PEDESTAL);
	Painter::set(level, secondItem, Terrain::PEDESTAL);

	// UNPORTED: the item block (:77-94). See the header.
	spd::javaLog(
		"VaultBookcaseTreasureRoom::paint(): UNPORTED item block "
		"(findPrizeItem/VaultLevel loot/Level::drop/PotionOfLiquidFlame); "
		"terrain painted only");

	// Java: level.addItemToSpawn(new PotionOfLiquidFlame()) (:94) -- the potion
	// class is ported, so the spawn list entry is real.
	level.addItemToSpawn(
		spd::makeRef<items::potions::PotionOfLiquidFlame>());

	Painter::drawInside(level, *this, *entranceDoor, 2, Terrain::EMPTY_SP);
}

const char* VaultBookcaseTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultBookcaseTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultBookcaseTreasureRoom",
	VaultBookcaseTreasureRoom);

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
