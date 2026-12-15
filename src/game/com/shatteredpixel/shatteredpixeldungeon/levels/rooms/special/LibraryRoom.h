// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LibraryRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/LibraryRoom.java (80 lines)
//
// WHAT THIS IS: the locked library. It walls itself, lines the top interior
// row with bookshelves, carves the entrance inward, drops 1-3 scrolls (the
// first is Identify or Remove Curse, the rest come from the level prize pool
// or the scroll deck), locks the entrance and adds an IronKey.
//
// PORTED
//   * paint() (:39-66) in full up to the drops: the painting, the bookshelf
//     row, drawInside, the placement retry draws and the first-scroll draw.
//   * prize() (:68-79): the TrinketCatalyst / Scroll prize lookups and the
//     Generator fallback.
//
// UNPORTED DEPENDENCIES
//   * Level::drop is a loud stub in this build, so paint() refuses at the
//     first actual drop after every preceding draw is made.
//   * Level::findPrizeItem refuses when the level's prize list is non-empty
//     (Level.h documents the stub); with an empty list it returns null, which
//     the port handles exactly like Java.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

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
namespace special {

class LibraryRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"LibraryRoom";

	LibraryRoom() = default;
	~LibraryRoom() override = default;

	// Java: public void paint( Level level ) (:39-66)
	void paint(Level& level) override;

	// -fno-rtti type test: true for LibraryRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private static Item prize( Level level ) (:68-79)
	static spd::Ref<items::Item> prize(Level& level);
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
