// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultLongRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultLongRoom.java (74 lines)
//
// WHAT THIS IS: the abstract base of the long (21x11 or 11x21) vault rooms.
// One Random.Int(2) draw in the field initialiser picks the orientation while
// the room has no size yet; afterwards wide() follows the actual width/height.
// Subclasses paint in that orientation (VaultHallwayRoom, VaultLongRingsRoom,
// VaultTokensRoom).
//
// CONSTRUCTOR ORDER: VaultRoom's constructor (and its one size-category draw)
// runs first, then wide_ is drawn -- exactly Java's super-then-field order.
//
// SHADOW, NOT OVERRIDE: sizeFactor() is non-virtual in StandardRoom; see
// VaultRoom.h.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultLongRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultLongRoom";

	VaultLongRoom();

	// Java: @Override public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:49-67)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: @Override public int sizeFactor() { return 2; } (:69-72). SHADOW,
	// NOT OVERRIDE -- see VaultRoom.h.
	int sizeFactor() const;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected boolean wide() (:41-47)
	bool wide() const;

private:
	// Java: private boolean wide = Random.Int(2) == 0; (:39)
	bool wide_;
};

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
