// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultLongRoom
// (SPN v4.0.3). See VaultLongRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRoom.h"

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

using spd::game::com::watabou::utils::Random;

// Java: private boolean wide = Random.Int(2) == 0; (:39) -- runs after
// VaultRoom's constructor, exactly like a Java instance field initialiser.
VaultLongRoom::VaultLongRoom() : wide_(Random::Int(2) == 0) {}

// Java: protected boolean wide() (:41-47) -- the drawn flag only breaks the
// tie before the room has a size; afterwards the actual dimensions decide.
bool VaultLongRoom::wide() const {
	if (width() == height()) {
		return wide_;
	}
	return width() > height();
}

// Java: @Override public int minWidth() { return wide() ? 21 : 11; } (:49-52)
int VaultLongRoom::minWidth() const { return wide() ? 21 : 11; }
// Java: @Override public int maxWidth() { return minWidth(); } (:54-57)
int VaultLongRoom::maxWidth() const { return minWidth(); }
// Java: @Override public int minHeight() { return wide() ? 11 : 21; } (:59-62)
int VaultLongRoom::minHeight() const { return wide() ? 11 : 21; }
// Java: @Override public int maxHeight() { return minHeight(); } (:64-67)
int VaultLongRoom::maxHeight() const { return minHeight(); }

// Java: @Override public int sizeFactor() { return 2; } (:69-72) -- SHADOW,
// NOT OVERRIDE (StandardRoom.h is non-virtual), see VaultRoom.h.
int VaultLongRoom::sizeFactor() const { return 2; }

const char* VaultLongRoom::javaClassName() const { return JAVA_CLASS_NAME; }

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
