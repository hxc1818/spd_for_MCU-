// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretLibraryRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretLibraryRoom.java (109 lines)
//
// WHAT THIS IS: a hidden library. Bookshelves ring the room, an ellipse of
// EMPTY_SP floor opens the middle, a corridor is drawn inward from the
// entrance, and 2-3 weighted scrolls (no duplicates, sometimes exotic) are
// dropped on free floor cells.
//
// PORTED
//   * minWidth()/minHeight() (max(7, super)).
//   * paint(): the WALL ring, the BOOKSHELF ring, the EMPTY_SP ellipse, the
//     entrance corridor (chosen by which edge the door is on), the HIDDEN
//     entrance and the weighted scroll loop.
//
// REPRESENTATION DECISIONS
//   * Java's HashMap<Class<? extends Scroll>, Float> is a
//     LinkedHashMap<spd::Class*, float> in insertion order. The repo's
//     HashMap is insertion-ordered by documented decision (Java HashMap
//     order is a JVM artifact), and Random.chances() over the resulting
//     weights makes the exact same single Float draw.
//   * Scroll classes are registry entries (spd::findClass) and are
//     instantiated with spd::newInstance, exactly like Java's Reflection.
//
// UNPORTED DEPENDENCIES (TODOs at their Java call sites)
//   * ExoticCrystals.consumableExoticChance(): not ported. Java draws
//     Random.Float() inside the branch; the draw is kept so the stream stays
//     aligned, but the exotic swap cannot be decided.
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

class SecretLibraryRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretLibraryRoom";

	SecretLibraryRoom() = default;
	~SecretLibraryRoom() override = default;

	// Java: @Override public int minWidth() (:48-51) / minHeight() (:53-56)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:73-107)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretLibraryRoom and its bases.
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
