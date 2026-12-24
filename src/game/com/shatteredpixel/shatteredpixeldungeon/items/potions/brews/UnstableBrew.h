// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.UnstableBrew (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   brews/UnstableBrew.java (177 lines)
//
// PORTED:
//   * actions() (:55-60): Brew's list with AC_DRINK added back, and
//     defaultAction() (:62-65): AC_CHOOSE;
//   * the potionChances table (:67-80): the same 11 potions with Java's exact
//     weights (Healing 3, Experience 1, everything else 2);
//   * apply() (:82-102): under the NO_HEALING challenge Healing's weight is
//     temporarily set to 0, a weighted random potion is drawn, rerolled while
//     it is a must-throw potion, anonymized and applied, then the weight is
//     restored to 3;
//   * shatter() (:104-118): a weighted random potion, rerolled until it is a
//     must-throw potion or a PotionOfLevitation, anonymized, stored in
//     Item.curItem and shattered;
//   * value()/energyVal() (:125-134): 40 gold / 8 energy per quantity;
//   * identity: javaClassName(), the MessageClass chain
//     UnstableBrew -> Brew -> Potion -> Item -> Object, isInstanceOf and the
//     SPD_REGISTER_CLASS registration.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the instance initializer (:51-53) only assigns the sprite
//     (ItemSpriteSheet.BREW_UNSTABLE) -- an unported asset id, so image_
//     keeps Item's default (the Dagger policy).
//   * Reflection.newInstance(Class) (:89, :93, :106, :112): with no RTTI the
//     port's class identity is the JVM binary name and the catalogue is
//     resolved through the generated class registry (spd::newInstance), the
//     same factory table the save layer uses. No reflection system is
//     invented.
//   * Java's potionChances is a HashMap: its iteration order is unspecified
//     (the Random.h data-format hazard). The port keeps the static block's
//     insertion order, which is deterministic; exact roll-for-roll parity
//     with a particular JVM is not reproducible in the first place.
//   * mustThrowPots is private to Potion.java. Potion.cpp keeps it
//     file-local, so the port mirrors the set in UnstableBrew.cpp (the same
//     JVM names, documented there).
//   * isKnown() (:120-123) re-declares Brew's always-true answer; the port
//     inherits Brew::isKnown, which is identical.
//   * the nested Recipe (:136-175): items.Recipe is unported
//     alchemy/crafting UI, so there is no C++ base to derive from and the
//     subtree is skipped. It also needs Plant.Seed and ExoticPotion's maps.
//
// SHADOWING: Brew::isKnown shadows the non-virtual Potion::isKnown (see
// Brew.h). UnstableBrew adds nothing to that.
//
// BUNDLE: UnstableBrew adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/Brew.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

class UnstableBrew : public Brew {
public:
	const char* javaClassName() const override;

	// Java's instance initializer only assigns the unported sprite.
	UnstableBrew();
	~UnstableBrew() override = default;

	// Java (:55-60).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:62-65).
	spd::String defaultAction() override;

	// Java (:82-102). PARTIAL: the weighted random potion is applied; its own
	// effect is the potion's (see the .cpp).
	void apply(actors::hero::Hero* hero) override;

	// Java (:104-118). PARTIAL: the weighted random potion is shattered; its
	// own effect is the potion's (see the .cpp).
	void shatter(int32_t cell) override;

	// Java (:125-129) / (:131-134).
	int value() override;
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
