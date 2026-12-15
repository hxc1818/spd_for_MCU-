// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretLaboratoryRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretLaboratoryRoom.java (111 lines)
//
// WHAT THIS IS: a hidden alchemy lab. The centre is an ALCHEMY tile seeded
// with the Alchemy blob, two energy crystal stacks and 2-3 potions (weighted,
// no duplicates, sometimes exotic) fill the EMPTY_SP floor.
//
// PORTED
//   * paint(): the WALL ring, the EMPTY_SP floor, the HIDDEN entrance, the
//     ALCHEMY centre, the Alchemy blob seed, both energy-crystal retry loops
//     and the weighted potion loop (potionChances weights in Java's order,
//     zeroing a chosen entry, the exotic conversion check).
//
// REPRESENTATION DECISIONS
//   * Java's HashMap<Class<? extends Potion>, Float> is a
//     LinkedHashMap<spd::Class*, float> in insertion order. The repo's
//     HashMap is insertion-ordered by documented decision (Java HashMap
//     order is a JVM artifact), and Random.chances() over the resulting
//     weights makes the exact same single Float draw.
//   * Potion classes are registry entries (spd::findClass) and are
//     instantiated with spd::newInstance, exactly like Java's Reflection.
//
// UNPORTED DEPENDENCIES (TODOs at their Java call sites)
//   * Alchemy blob: resolved through the registry like Java's Class, so
//     Blob.seed() itself is the real call.
//   * EnergyCrystal: the class exists only as a registry stub, so the two
//     drops resolve it by name and keep the Random.IntRange(3, 5) draw in
//     Java's argument order.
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

class SecretLaboratoryRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretLaboratoryRoom";

	SecretLaboratoryRoom() = default;
	~SecretLaboratoryRoom() override = default;

	// Java: public void paint(Level level) (:67-109)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretLaboratoryRoom and its bases.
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
