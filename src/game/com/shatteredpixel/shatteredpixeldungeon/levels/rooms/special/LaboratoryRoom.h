// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LaboratoryRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/LaboratoryRoom.java (137 lines)
//
// WHAT THIS IS: the alchemy laboratory. It walls itself, puts an ALCHEMY tile
// in the corner opposite the entrance (seeding the Alchemy blob), drops an
// EnergyCrystal stack and 1-2 prizes, distributes alchemy-guide pages, then
// locks the entrance and adds an IronKey.
//
// PORTED
//   * paint() (:46-123) in full up to the unported objects: the painting, the
//     pot placement with its two-way draws, the chapter computation, the
//     placement retry draws for the crystal and the prizes, the locked
//     entrance and the key;
//   * prize() (:125-136): the TrinketCatalyst / PotionOfStrength lookups and
//     the Generator fallback.
//
// UNPORTED DEPENDENCIES (each is a TODO at its exact site in the .cpp)
//   * Alchemy blob (:66): registry stub; Blob.seed refuses loudly through it.
//   * EnergyCrystal (:74): not ported, so its drop is skipped after the
//     placement draw.
//   * journal.Document / Document.ALCHEMY_GUIDE and AlchemyPage (:87-118):
//     Document is unported, so the number of missing pages -- and therefore
//     how many placement draws Java would make -- cannot be known. The whole
//     block is a TODO; chapter is still computed because Java computes it
//     before the block.
//   * Level::drop / findPrizeItem are loud stubs in this build.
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

class LaboratoryRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"LaboratoryRoom";

	LaboratoryRoom() = default;
	~LaboratoryRoom() override = default;

	// Java: public void paint( Level level ) (:46-123)
	void paint(Level& level) override;

	// -fno-rtti type test: true for LaboratoryRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private static Item prize( Level level ) (:125-136)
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
