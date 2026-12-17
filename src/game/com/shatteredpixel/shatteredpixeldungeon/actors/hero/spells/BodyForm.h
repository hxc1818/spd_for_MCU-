// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. BodyForm (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/BodyForm.java (141 lines)
//
// PORTED:
//   * INSTANCE, icon() (:44-47), desc() (:49-52), chargeUse() = 2
//     (:54-57), canCast()'s talent gate (:59-62), onCast()'s window hook
//     (:64-69) and duration() (:71-73);
//   * the nested BodyFormBuff (:75-139): POSITIVE, TRINITY_FORM icon, the
//     duration-based fade, setEffect()/effect round-trip, the enchant/glyph
//     accessors and their description.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon and BuffIndicator are ported: icon() returns
//     HeroIcon::BODY_FORM and the buff's icon BuffIndicator::TRINITY_FORM.
//   * Java's `Bundlable effect` is a Ref<Bundlable> (a saved object with
//     identity). The save key "effect" is Java's.
//   * `effect instanceof Weapon.Enchantment / Armor.Glyph`: Bundlable has no
//     isInstanceOf seam in this tree (-fno-rtti) and the two candidate types
//     are unrelated bases, so the family test is Catalog membership
//     (Catalog.ENCHANTMENTS / Catalog.GLYPHS are exactly those families --
//     the same assignability information WndItemtypeSelect uses), followed by
//     the base's own isInstanceOf chain on the downcast reference. A
//     non-cataloged Enchantment/Glyph subclass (a test double) reads as null.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * none: the enchant/glyph accessors are the catalog seam above. The
//     onCast window is windows::WndItemtypeSelect and the application itself
//     lives in windows::WndUseTrinity.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class BodyForm extends ClericSpell (:40).
class BodyForm : public ClericSpell {
public:
	// Java (:75-139): public static class BodyFormBuff extends FlavourBuff.
	class BodyFormBuff;

	// Java: public static BodyForm INSTANCE = new BodyForm(); (:42).
	static BodyForm& INSTANCE;

	BodyForm() = default;
	~BodyForm() override = default;

	// Java (:44-47).
	int32_t icon() override;

	// Java (:49-52).
	spd::String desc() override;

	// Java (:54-57).
	float chargeUse(Hero& hero) override;

	// Java (:59-62).
	bool canCast(Hero& hero) override;

	// Java (:64-69).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:71-73).
	static int32_t duration();

	const messages::MessageClass* messageClass() const override;
};

// Java (:75-139). Out of line, see the header note.
class BodyForm::BodyFormBuff : public buffs::FlavourBuff {
public:
	// Java: private Bundlable effect; (:81) -- the saved object.
	spd::Ref<spd::Bundlable> effect;

	// Java's instance initializer (:77-79): POSITIVE.
	BodyFormBuff();

	// Java (:83-86): BuffIndicator.TRINITY_FORM.
	int32_t icon() override;

	// Java (:88-91): icon.hardlight(1, 0, 0).
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:93-96).
	float iconFadePercent() override;

	// Java (:98-100).
	void setEffect(spd::Ref<spd::Bundlable> newEffect);

	// Java (:102-107) / (:109-114).
	items::weapon::Weapon::Enchantment* enchant();
	items::armor::Armor::Glyph* glyph();

	// Java (:116-124).
	spd::String desc() override;

	// Java (:126-138).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
