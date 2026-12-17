// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.Trinity (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/cleric/Trinity.java (562 lines).
//
// WHAT THIS IS: the Cleric armor ability that holds three imbued effects
// (body/mind/spirit form) and, when used, opens a window to apply one of them.
//
// PORTED IN FULL (headless):
//   * baseChargeUse = 25 (the instance initializer);
//   * the three form fields and the save format: "body_form"/"mind_form"/
//     "spirit_form", written only when non-null and restored only when the
//     key is present (Java's exact conditionals);
//   * talents() (BODY_FORM, MIND_FORM, SPIRIT_FORM, HEROIC_ENERGY),
//     messageClass(), and activate()'s "no imbue" branch;
//   * targetedPos()'s mind-form branch: the checked Item downcast, then
//     Item::targetingPos (itself a loud stub in this build).
//
// LOUD, DOCUMENTED STUBS:
//   * activate()'s else branch -- GameScene.show(new WndUseTrinity(armor)) is
//     wired to windows/WndUseTrinity; the window's remaining per-form UI seams
//     are listed in WndUseTrinity.h.
//   * targetedPos() -- the base ArmorAbility::targetedPos and Item::
//     targetingPos are both loud stubs (Ballistica/cell selector); nothing
//     here can return a real cell.
//   * trinityItemUseText()/trinityChargeUsePerEffect() are ported with one
//     representation change: Java takes a Class<?> and asks
//     X.class.isAssignableFrom(cls); -fno-rtti has no hierarchy metadata for a
//     bare Class, so the port takes the form object itself and asks its
//     isInstanceOf chain (the RecallInscription$UsedItemTracker precedent).
//     The rare enchantment/glyph lists are the real Weapon.Enchantment.rare /
//     Armor.Glyph.rare tables. trinityChargeUsePerEffect reads
//     Dungeon.hero.armorAbility, exactly like Java.
//   * icon() is ported (HeroIcon::TRINITY).
//
// SHADOW NOTES (frozen bases): ArmorAbility::targetedPos is non-virtual in the
// port, so Trinity::targetedPos is a C++ SHADOW, not an override -- a
// Trinity-typed call runs it, an ArmorAbility-typed call binds the base.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

// Java: public class Trinity extends ArmorAbility (Trinity.java:80).
class Trinity : public ArmorAbility {
public:
	// Java's instance initializer (:82-84): baseChargeUse = 25f.
	Trinity();

	// Java (:90-99). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:101-107). C++ SHADOW of the non-virtual ArmorAbility::targetedPos
	// -- see the header note.
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:307-310): HeroIcon.TRINITY.
	int32_t icon() override;

	// Java (:499-531) / (:533-560). `form` is the stored form object Java
	// passes as `cls` (see the header note).
	static spd::String trinityItemUseText(const spd::Bundlable& form);
	static float trinityChargeUsePerEffect(const spd::Bundlable& form);

	// Java (:312-315), declaration order.
	std::vector<Talent> talents() override;

	// Java (:291-305).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Port-only accessors for the private form fields: Java's WndUseTrinity
	// and WndItemConfirm are Trinity's nested classes and read/write them
	// directly, but in C++ they are separate classes in windows/. Java has no
	// such methods.
	enum class Form { BODY, MIND, SPIRIT };
	spd::Ref<spd::Bundlable> formAt(Form form) const;
	void setForm(Form form, spd::Ref<spd::Bundlable> value);

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:86-88): private Bundlable bodyForm/mindForm/spiritForm = null.
	// Ref-owned after a restore, exactly like Armor::glyph (Armor.cpp).
	spd::Ref<spd::Bundlable> bodyForm;
	spd::Ref<spd::Bundlable> mindForm;
	spd::Ref<spd::Bundlable> spiritForm;
};

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
