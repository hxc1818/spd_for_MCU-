// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultAlternatingFireRoom (SPN v4.0.3). See VaultAlternatingFireRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultAlternatingFireRoom.h"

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

void VaultAlternatingFireRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultAlternatingFireRoom::paint(): connected room has no "
				"Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	const Point c = center();
	Painter::set(level, c, Terrain::PEDESTAL);

	// UNPORTED: Item i = ((VaultLevel)level).createEquipment(0);
	//           if (i != null) level.drop(i, level.pointToCell(c));
	// VaultLevel is a registry stub and Level::drop is a loud stub (Item and
	// Heap placement). No RNG is consumed by this Java code.

	int cell;
	bool alternate = false;
	for (int x = left + 2; x <= right - 2; x++) {
		for (int y = top + 2; y <= bottom - 2; y++) {
			cell = x + y * level.width();
			if (level.map[static_cast<size_t>(cell)] != Terrain::PEDESTAL) {
				// UNPORTED: VaultLevel.VaultFlameTrap.setupTrap(
				//     level, cell, alternate ? 1 : 0, 2, 1);
				// VaultLevel (and its nested trap) is unported.
			}
			alternate = !alternate;
		}
	}
	// The alternation only fed the unported trap setup above; keep the reads so
	// the faithful loop is not "set but unused".
	(void)alternate;
}

// Java precedence: (super.canPlaceItem(p, l) && p.x == left+1) || p.y == top+1
//                  || p.x == right-1 || p.y == bottom-1.
bool VaultAlternatingFireRoom::canPlaceItem(const Point& p, Level& l) const {
	return (Room::canPlaceItem(p, l) && p.x == left + 1) || p.y == top + 1 ||
	       p.x == right - 1 || p.y == bottom - 1;
}

bool VaultAlternatingFireRoom::canPlaceCharacter(const Point& p,
                                                 Level& l) const {
	(void)p;
	(void)l;
	return false;
}

const char* VaultAlternatingFireRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultAlternatingFireRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultAlternatingFireRoom",
	VaultAlternatingFireRoom);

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
