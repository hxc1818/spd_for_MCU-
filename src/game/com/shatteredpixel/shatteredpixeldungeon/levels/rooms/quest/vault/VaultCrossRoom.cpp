// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultCrossRoom
// (SPN v4.0.3). See VaultCrossRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultCrossRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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

using spd::game::com::watabou::utils::Point;

using painters::Painter;

void VaultCrossRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fill(level, *this, 4, 1, 4, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 1, 4, 1, 4, Terrain::EMPTY);

	Painter::set(level, center(), Terrain::PEDESTAL);

	// UNPORTED: VaultSentry sentry = new VaultSentry(); plus pos, scanLength,
	// scanWidth, afterScanCooldown, scanDirs and level.mobs.add(sentry). It is a
	// Wave 33A mob; its registry entry is still the unportedClass() stub.

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultCrossRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

const char* VaultCrossRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultCrossRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultCrossRoom",
	VaultCrossRoom);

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
