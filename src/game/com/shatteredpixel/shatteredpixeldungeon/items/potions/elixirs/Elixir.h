// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.Elixir (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/Elixir.java (45 lines)
//
// PORTED:
//   * the abstract apply(Hero) contract (:29), Java's only abstract member;
//   * isKnown() (:31-34): an elixir is always known;
//   * value() (:36-39) -- 60 per quantity -- and energyVal() (:41-44) -- 12 per
//     quantity;
//   * the identity seams (javaClassName/isInstanceOf/messageClass).
//
// SHADOWING, NOT OVERRIDING (docs/HANDOVER.md, known risk 3): Java's isKnown()
// overrides Potion.isKnown(), but the frozen Potion declares it non-virtual, so
// Elixir::isKnown() only shadows it. Called on an Elixir (or a reference to
// one) it behaves exactly like Java; called through Potion& the base body runs
// instead. The same applies to Potion's identify()/name()/info()/desc()/
// isIdentified()/defaultAction(), whose bodies call Potion::isKnown()
// non-virtually.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * drinking is Potion::drink, a loud stub in this build (it needs the
//     Hero's backpack, Sample, HeroSprite, Catalog and Talent). apply() --
//     Java's only elixir-specific step -- is the callable entry point;
//   * each elixir's `image = ItemSpriteSheet...` initializer is an unported
//     asset id and is omitted (the Dagger policy);
//   * each elixir's nested Recipe is skipped: items.Recipe is unported
//     (alchemy/crafting UI), so there is no C++ base to derive from.
//
// BUNDLE: Elixir adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

class Elixir : public Potion {
public:
	Elixir() = default;
	~Elixir() override = default;

	// Java (:29): public abstract void apply( Hero hero );
	void apply(actors::hero::Hero* hero) override = 0;

	// Java (:31-34). SHADOW of Potion::isKnown (non-virtual base; see the
	// header note).
	bool isKnown() const;

	// Java (:36-39).
	int value() override;

	// Java (:41-44).
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
