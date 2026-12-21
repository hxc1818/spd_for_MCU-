// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfPurity (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfPurity.java (104 lines)
//
// PORTED:
//   * the class identity chain PotionOfPurity -> Potion -> Item and its
//     registration (SPD_REGISTER_CLASS), so a save restores it by binary name;
//   * shatter() (:54-90): the PathFinder distance flood over not(solid) with
//     DISTANCE, the BlobImmunity-driven blob sweep (every affected blob with
//     volume is cleared on every reachable cell), splash(), and on a hero-FOV
//     cell the SHATTER sound, identify and freshness message. The Speck
//     DISCOVER burst is particle VFX and is skipped;
//   * value() (:100-103): 40 * quantity once known, Potion's price otherwise;
//   * apply() (:92-98): GLog.w(protected), Buff.prolong(BlobImmunity,
//     BlobImmunity.DURATION) through the hero's shared owner (a hero without
//     one refuses loudly, the PotionOfHealing convention), SpellSprite.show
//     (PURITY) -- real, and a no-op headless without a hero sprite/scene -- and
//     identify().
//
// NOT PORTED -- guarded, never faked (see the .cpp for each site):
//   * the instance initializer's icon (:49) -- an unported asset id;
//   * shatter()'s Speck DISCOVER burst (:75) -- particle VFX (rendering only).
//
// BUNDLE: PotionOfPurity adds no save keys (Item's format is the whole item).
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

class PotionOfPurity : public Potion {
public:
	const char* javaClassName() const override;

	// Java's instance initializer (:48-52). Only the unported icon is in it;
	// Potion's constructor does the rest.
	PotionOfPurity();
	~PotionOfPurity() override = default;

	// Java (:54-90). The blob sweep, splash and FOV tail are real; the Speck
	// DISCOVER burst is skipped (see the header note).
	void shatter(int32_t cell) override;

	// Java (:92-98).
	void apply(actors::hero::Hero* hero) override;

	// Java (:100-103).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:44): private static final int DISTANCE = 3. The sweep radius of
	// shatter().
	static constexpr int32_t DISTANCE = 3;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
