// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalVaultRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/CrystalVaultRoom.java (106 lines)
//
// WHAT THIS IS: the fixed 7x7 crystal vault. Two prizes (wand/ring/artifact,
// cycled without repeats) sit on pedestals opposite each other; the second one
// may instead be a CrystalMimic. It hands out a CrystalKey and an IronKey and
// locks the entrance.
//
// PORTED
//   * the four fixed-size overrides (:47-51);
//   * paint() (:53-90): the three fills, the centre cell, the prize-class
//     shuffle, both prize draws, the opposite-neighbour placement retry, the
//     crystal chest, the mimic chance draw and both pedestals, plus the keys;
//   * prize() (:92-100): the rotate-and-draw loop with the challenge filter.
//
// REPRESENTATION DECISIONS
//   * RatSkull.exoticChanceMultiplier() and MimicTooth.mimicChanceMultiplier()
//     are unported trinkets. With neither equipped the multipliers are
//     exactly 1.0f, the only representable state, so altChance starts at
//     1/10f and the `if (altChance > 0.1f)` branch is kept verbatim (dead in
//     Java without trinkets too). The Random.Float() draw is preserved.
//   * `Mimic.spawnAt(i2Pos, CrystalMimic.class, i2)` passes the binary class
//     name; the port's spawnAt takes exactly that const char*.
//   * `Challenges.isItemBlocked(prize)` needs the `prize instanceof Dewdrop`
//     answer; Dewdrop IS ported, so the port asks isInstanceOf().
//
// UNPORTED DEPENDENCIES: RatSkull, MimicTooth (multipliers fixed at 1.0f);
// Level::drop (loud stub); Generator selections that name unported classes.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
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

class CrystalVaultRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"CrystalVaultRoom";

	CrystalVaultRoom();
	~CrystalVaultRoom() override = default;

	// Java: @Override public int minHeight() { return 7; } (:48)
	//          maxHeight() (:49) minWidth() (:50) maxWidth() (:51)
	int minHeight() const override;
	int maxHeight() const override;
	int minWidth() const override;
	int maxWidth() const override;

	// Java: public void paint( Level level ) (:53-90)
	void paint(Level& level) override;

	// -fno-rtti type test: true for CrystalVaultRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private Item prize() (:92-100)
	spd::Ref<items::Item> prize();

	// Java: private ArrayList<Generator.Category> prizeClasses = new
	// ArrayList<>(Arrays.asList(WAND, RING, ARTIFACT)); (:102-105)
	spd::ArrayList<items::Generator::Category> prizeClasses;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
