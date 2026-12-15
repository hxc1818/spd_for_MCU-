// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultCircleRoom
// (SPN v4.0.3). See VaultCircleRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultCircleRoom.h"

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

void VaultCircleRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	Painter::fill(level, *this, 4, 1, 4, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 1, 4, 1, 4, Terrain::EMPTY);

	Painter::set(level, center(), Terrain::PEDESTAL);

	// UNPORTED: VaultSentry sentry = new VaultSentry(); sentry.pos =
	// level.pointToCell(center()); sentry.afterScanCooldown = 2;
	// sentry.scanLength = 4.49f; then the switch below assigns scanWidth and
	// scanDirs; finally level.mobs.add(sentry). VaultSentry is a Wave 33A mob
	// whose registry entry here is the unportedClass() stub.
	//
	// The draw itself is part of the room's RNG stream, so it is kept.
	const int sentryVariant = Random::Int(3);
	(void)sentryVariant;

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultCircleRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *entry.value, 4, Terrain::EMPTY);
	}
}

bool VaultCircleRoom::canPlaceCharacter(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

const char* VaultCircleRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultCircleRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultCircleRoom",
	VaultCircleRoom);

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
