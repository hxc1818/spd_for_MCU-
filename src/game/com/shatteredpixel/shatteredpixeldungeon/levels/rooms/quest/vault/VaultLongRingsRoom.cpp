// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultLongRingsRoom
// (SPN v4.0.3). See VaultLongRingsRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRingsRoom.h"

#include <array>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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

void VaultLongRingsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::fill(level, *this, 4, Terrain::WALL);

	if (wide()) {
		Painter::fill(level, *this, 8, 4, 8, 4, Terrain::EMPTY);
	} else {
		Painter::fill(level, *this, 4, 8, 4, 8, Terrain::EMPTY);
	}

	// Java: Point c = center();
	//       Item i = level.findPrizeItem(EquipableItem.class);
	//       if (i != null) level.drop(i, level.pointToCell(c));
	const spd::Class* const equipable = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem");
	const spd::Ref<items::Item> prize = level.findPrizeItem(equipable);
	if (prize != nullptr) {
		// UNPORTED: level.drop(prize, level.pointToCell(center())) --
		// Level::drop is a loud stub until Heap placement lands.
	}

	// two enemies
	for (int n = 0; n < 2; n++) {
		// UNPORTED: Mob enemy = level.createMob();
		// The wander chain below only configured the unported mob, but it
		// consumes the RNG stream, so it is built exactly as Java does.
		std::array<int32_t, 20> wanderPositions;
		wanderPositions[0] = randomWander(level, -1);
		for (size_t idx = 1; idx < wanderPositions.size(); idx++) {
			wanderPositions[idx] =
				randomWander(level, wanderPositions[idx - 1]);
		}
		(void)wanderPositions;
		// UNPORTED: enemy.pos = wanderPositions[0];
		//           enemy.setupStealthGameplayWanderPositions(wanderPositions, 0);
		//           enemy.state = enemy.WANDERING; level.mobs.add(enemy);
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultLongRingsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

int VaultLongRingsRoom::randomWander(Level& level, int previous) {
	int pos;
	do {
		pos = level.pointToCell(random(1));
	} while (level.map[static_cast<size_t>(pos)] == Terrain::WALL ||
	         level.map[static_cast<size_t>(pos)] == Terrain::WALL_DECO ||
	         level.distance(pos, previous) < 6);
	return pos;
}

const char* VaultLongRingsRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultLongRingsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultLongRingsRoom",
	VaultLongRingsRoom);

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
