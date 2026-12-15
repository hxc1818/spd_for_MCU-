// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretHoneypotRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretHoneypotRoom.java (72 lines)
//
// WHAT THIS IS: a hidden room whose centre holds a shattered honeypot with a
// bee, a new honeypot and a random bomb dropped elsewhere.
//
// PORTED
//   * paint() completely: the WALL ring, the EMPTY floor, the broken-pot
//     position halfway between the centre and the entrance, the ShatteredPot
//     heap, the Bee (spawn, full HP, pot info), the two placeItem() drops and
//     the HIDDEN entrance. Level::drop is a loud stub in this build
//     (ShopRoom convention), so the first drop aborts at runtime.
//
// REPRESENTATION DECISIONS
//   * The entrance Door is read once; Java calls entrance() twice (x, then
//     y) but the accessor caches, so the result is identical.
//   * Bomb::random() returns Item& in the port (Java may return a new
//     DoubleBomb); the port's Bomb::random() refuses that branch (Bomb.h).
//
// UNPORTED DEPENDENCIES: none of the classes named by paint() is missing.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace levels {
namespace rooms {
namespace secret {

class SecretHoneypotRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretHoneypotRoom";

	SecretHoneypotRoom() = default;
	~SecretHoneypotRoom() override = default;

	// Java: @Override public void paint(Level level) (:36-62)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretHoneypotRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private void placeItem(Item item, Level level) (:64-71)
	void placeItem(spd::Ref<items::Item> item, Level& level);
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
