// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultRingsRoom
// (SPN v4.0.3). See VaultRingsRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRingsRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

using painters::Painter;

void VaultRingsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::fill(level, left + 2, top + 2, 3, 3, Terrain::WALL);
	Painter::fill(level, right - 4, top + 2, 3, 3, Terrain::WALL);
	Painter::fill(level, left + 2, bottom - 4, 3, 3, Terrain::WALL);
	Painter::fill(level, right - 4, bottom - 4, 3, 3, Terrain::WALL);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultRingsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	// UNPORTED: the enemy block (:54-102).
	//   boolean nextToEntry ...;
	//   do { enemy = level.createMob();
	//       if (Char.hasProp(enemy, Char.Property.LARGE)) valid = false;
	//       if (nextToEntry && !(enemy instanceof VaultSkeleton
	//                            || enemy instanceof VaultDM100))
	//           valid = false; ... } while (!valid);
	//   do { enemy.pos = level.pointToCell(random(1));
	//   } while (level.map[enemy.pos] == Terrain.WALL);
	//   enemy.state = enemy.WANDERING; level.mobs.add(enemy);
	//   int[] wanderPositions = { ... nine ring cells ... };
	//   Random.shuffle(wanderPositions);
	//   enemy.setupStealthGameplayWanderPositions(wanderPositions, 0);
	//   for (Class<?extends Mob> cls : toReturn)
	//       ((VaultLevel) level).returnMob(cls);
	// VaultLevel is a registry stub at this commit and the vault mobs are
	// Wave 33A stubs, so the spawn, its retry loops and its RNG draws are
	// skipped. Char.hasProp itself is ported (Char.h).
	spd::javaLog(
		"VaultRingsRoom::paint(): UNPORTED enemy spawn (VaultLevel + Wave "
		"33A vault mobs); terrain painted only");
}

const char* VaultRingsRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultRingsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultRingsRoom",
	VaultRingsRoom);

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
