// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// EnergyCrystal (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   EnergyCrystal.java (86 lines):
//
//   * the instance initialiser (:38-41): stackable. `image =
//     ItemSpriteSheet.ENERGY` is an unported asset id, so image_ keeps Item's
//     default (the Dagger policy);
//   * the two constructors (:43-49): the no-arg one is this(1), the int one
//     assigns the quantity field directly exactly like Java;
//   * actions() (:51-54): an empty list -- a crystal is never dropped or
//     thrown, it is consumed on pickup;
//   * doPickUp() (:56-74) for the state the headless core can carry:
//     Statistics.itemTypesDiscovered (through the class registry -- the
//     Java Class object is the registry entry here), Dungeon.energy +=
//     quantity and hero.spendAndNext(pickupDelay()) are real;
//   * isUpgradable()/isIdentified() (:76-84).
//
// SKIPPED (each at its Java line): Catalog.setSeen(getClass()) (:59, Catalog
// unported -- the same journal skip as Gold), GameScene.pickUp (:65, toolbar
// animation only, GameScene.java:1282-1284), the floating status text
// (:66, CharSprite/FloatingText unported) and the pickup sound (:69).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class EnergyCrystal : public Item {
public:
	const char* javaClassName() const override;

	// Java (:43-49).
	EnergyCrystal();
	explicit EnergyCrystal(int32_t value);
	~EnergyCrystal() override = default;

	// Java (:51-54): always empty.
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:56-74). PARTIAL: see the header note.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java (:76-79).
	bool isUpgradable() override;

	// Java (:81-84).
	bool isIdentified() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
