// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretChestChasmRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretChestChasmRoom.java (117 lines)
//
// WHAT THIS IS: a hidden chasm room with four locked chests in the corners of
// the inner floor and up to four golden keys on the chasm's inner corners,
// plus a levitation potion in the level's item queue. The 8..9 size range is
// fixed so the room always requires two levitation potions.
//
// PORTED
//   * minWidth()/maxWidth()/minHeight()/maxHeight() (8..9).
//   * paint() completely: the WALL ring, the CHASM interior, the four
//     EMPTY_SP chest cells with their LOCKED_CHEST heaps, the four key cells
//     and the levitation potion. Level::drop is a loud stub in this build
//     (ShopRoom convention), so the first chest drop aborts at runtime.
//
// REPRESENTATION DECISIONS
//   * Java mutates one Point through the four corners; the port does the same
//     (only its x/y fields, never a Point copy-assign).
//   * The repeated 4-line chest block is one file-local helper; Java repeats
//     it verbatim, the order and the heap re-check are unchanged.
//
// UNPORTED DEPENDENCIES: none of the classes named by paint() is missing.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

class SecretChestChasmRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretChestChasmRoom";

	SecretChestChasmRoom() = default;
	~SecretChestChasmRoom() override = default;

	// Java: @Override public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:38-56)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: @Override public void paint(Level level) (:58-116)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretChestChasmRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
