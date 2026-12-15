// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfHealing (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfHealing.java (92 lines)
//
// PORTED:
//   * the instance initializer's data (:45-49): bones = true;
//   * apply() (:52-56): identify(), cure(hero), heal(hero);
//   * heal(Char) (:58-69): the NO_HEALING challenge branch
//     (pharmacophobiaProc) and the Healing buff with Java's 0.8*HT+14 pool,
//     0.25f per-tick fraction and 0 flat amount;
//   * pharmacophobiaProc(Hero) (:71-74): a Poison buff of 4 + lvl/2;
//   * cure(Char) (:76-86): detach all nine debuffs;
//   * value() (:89-91) including the isKnown() branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:46) -- an unported asset id;
//   * GLog.p(...) (:66): GLog is unported (message only).
//
// BUNDLE: PotionOfHealing adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

class PotionOfHealing : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:45-49): the instance initializer.
	PotionOfHealing();
	~PotionOfHealing() override = default;

	// Java (:52-56).
	void apply(actors::hero::Hero* hero) override;

	// Java: public static void heal( Char ch ) (:58-69).
	static void heal(actors::Char& ch);

	// Java: public static void pharmacophobiaProc( Hero hero ) (:71-74).
	static void pharmacophobiaProc(actors::hero::Hero& hero);

	// Java: public static void cure( Char ch ) (:76-86).
	static void cure(actors::Char& ch);

	// Java (:89-91).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
