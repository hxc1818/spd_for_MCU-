// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// Trinket (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/Trinket.java (137 lines) on the ported Item base (Item.h).
//
// PORTED:
//   * the instance initializer (:35-39): levelKnown = true, unique = true.
//     `image = ItemSpriteSheet...` is an unported asset id, so image_ keeps
//     Item's default (the Dagger policy);
//   * isUpgradable() (:41-44) = false and energyVal() (:71-73) = 5;
//   * trinketLevel(Class) (:48-60) -- the Class parameter is the JVM binary
//     name and Belongings::getItem is the ported lookup. Java's
//     `belongings == null` guard has no C++ counterpart: Belongings is a
//     value member of Hero and can never be null;
//   * info() (:62-67) = Item::info() + "\n\n" + statsDesc();
//   * restoreFromBundle() (:75-79), which re-marks levelKnown/cursedKnown for
//     pre-2.5 saves;
//   * the nested PlaceHolder (:81-107), registered under its exact
//     $-qualified JVM name.
//
// SEAM: the nested UpgradeTrinket (:109-136) extends items.Recipe, which is
// not ported (there is no Recipe class in this tree), so it cannot be
// declared here. Its Java contract, for the batch that ports Recipe:
//   testIngredients: exactly one ingredient, a Trinket, with level() < 3;
//   cost:            that trinket's upgradeEnergyCost();
//   brew:            duplicate the ingredient, zero the ingredient's quantity,
//                    upgrade the copy, Catalog.countUse(copy.getClass());
//   sampleOutput:    ingredient.duplicate().upgrade().
// It is not a Bundlable, so the class registry does not list it either.
//
// -fno-rtti: the Messages chain is Trinket -> Item -> java.lang.Object, and
// PlaceHolder -> Trinket -> Item.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class Trinket : public Item {
public:
	Trinket();
	~Trinket() override = default;

	// Java (:81): public static class PlaceHolder extends Trinket.
	// Declared here and defined after Trinket: a nested class cannot derive
	// from its still-incomplete enclosing class.
	class PlaceHolder;

	// Java (:41-44).
	bool isUpgradable() override;

	// Java (:62-67).
	spd::String info() override;

	// Java (:69): public abstract String statsDesc();
	virtual spd::String statsDesc() = 0;

	// Java (:71-73).
	int energyVal() override;

	// Java keeps Item's buffedLvl() (:383-393), whose only difference from
	// level() is the Degrade reduction. Degrade is not ported, so the
	// reachable branch is level(); Item::buffedLvl() is a loud stub for the
	// unported branch and would abort once a Hero exists.
	int buffedLvl() override;

	// Java (:75-79).
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:46): protected abstract int upgradeEnergyCost();
	// Public in C++ so Recipe.cpp's UpgradeTrinketRecipe can invoke it.
	virtual int32_t upgradeEnergyCost() = 0;

protected:
	// Java (:48-60): protected static int trinketLevel(Class<? extends
	// Trinket>). Without RTTI the Class is its JVM binary name.
	static int32_t trinketLevel(const char* trinketType);
};

// Java (:81-107), out of line.
class Trinket::PlaceHolder : public Trinket {
public:
	PlaceHolder();

	// Java (:92-95): isSimilar(Item) is `item instanceof Trinket`.
	bool isSimilar(const Item& item) const override;

	// Java (:97-100).
	spd::String info() override;

	// Java (:102-105).
	spd::String statsDesc() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:87-90).
	int32_t upgradeEnergyCost() override;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
