// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   KingsCrown.java (129 lines)
//
// PORTED:
//   * the instance initializer (:48-54): WEAR as the default action and
//     unique. `image = ItemSpriteSheet.CROWN` is an unported asset id, so
//     image_ keeps Item's default (the Dagger policy);
//   * actions() (:56-61), adding AC_WEAR to Item's DROP/THROW;
//   * execute(WEAR) (:63-78): curUser is set, a worn armor opens the ability
//     window (unported UI, refuses), no armor only logs "naked" (skipped);
//   * isUpgradable()/isIdentified() (:80-88);
//   * upgradeArmor() (:90-127) up to the first unported dependency: detach is
//     a loud stub in Item, the Catalog hook is skipped (journal state),
//     spend/busy are real, then ClassArmor (unported) refuses. The ability
//     assignment and Talent.initArmorTalents are written faithfully after it;
//     the armor swap needs ClassArmor, and the sprite/Sample tail is
//     rendering and audio.
//
// -fno-rtti: the Messages chain is KingsCrown -> Item -> java.lang.Object and
// javaClassName() is the JVM binary name.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
namespace abilities {
class ArmorAbility;
}  // namespace abilities
}  // namespace hero
}  // namespace actors

namespace items {

namespace armor {
class Armor;
}

class KingsCrown : public Item {
public:
	// Java (:46): private static final String AC_WEAR = "WEAR";
	static constexpr const char* AC_WEAR = "WEAR";

	KingsCrown();
	~KingsCrown() override = default;

	// Java (:56-61).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:63-78). PARTIAL: the ability window is unported UI.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:80-88).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:90-127). PARTIAL: see the header note. `armor` is a non-owning
	// borrow of the hero's equipment (the BrokenSeal::affixToArmor rule);
	// `ability` is Java's possibly-null ArmorAbility.
	void upgradeArmor(
		actors::hero::Hero* hero, armor::Armor* armor,
		const spd::Ref<actors::hero::abilities::ArmorAbility>& ability);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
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
