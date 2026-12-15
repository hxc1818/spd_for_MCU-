// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultRingRoom
// (SPN v4.0.3). See VaultRingRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRingRoom.h"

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

void VaultRingRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::fill(level, *this, 4, Terrain::WALL);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultRingRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	bool nextToEntry = false;
	for (const auto& entry : connected.entries()) {
		if (entry.key->isEntrance()) {
			nextToEntry = true;
		}
	}
	(void)nextToEntry;

	// UNPORTED: the wandering-enemy block (:57-97).
	//   Mob enemy; do { enemy = level.createMob();
	//       if (nextToEntry && !(enemy instanceof VaultSkeleton
	//                            || enemy instanceof VaultDM100)) valid = false;
	//   } while (!valid);
	//   int[] wanderPositions = ... (Random.Int(2) picks the order);
	//   int idx = Random.Int(4);
	//   enemy.pos = wanderPositions[idx];
	//   enemy.setupStealthGameplayWanderPositions(wanderPositions, idx);
	//   enemy.state = enemy.WANDERING; level.mobs.add(enemy);
	//   for (Class<?extends Mob> cls : toReturn)
	//       ((VaultLevel) level).returnMob(cls);
	// VaultLevel is a registry stub at this commit, so the tier tables and
	// returnMob() cannot be expressed, and VaultSkeleton/VaultDM100 (Wave 33A)
	// are unported registry stubs. Calling the stub factories would abort, and
	// the do/while would never terminate while nextToEntry is true. The RNG
	// draws of the block are therefore skipped with it.
	spd::javaLog(
		"VaultRingRoom::paint(): UNPORTED enemy spawn (VaultLevel tier "
		"tables / Wave 33A vault mobs); terrain painted only");
}

const char* VaultRingRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultRingRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultRingRoom",
	VaultRingRoom);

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
