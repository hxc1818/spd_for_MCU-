// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Spell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   Spell.java (77 lines):
//
//   * identity, the talent factors (:33-37), the instance initializer
//     (:39-42: stackable + CAST as the default action), actions() (:45-49),
//     execute()'s structure (:51-65) with the MagicImmune guard (MagicImmune
//     IS ported), isIdentified() (:68-70) and isUpgradable() (:73-75);
//   * the abstract onCast() (:77).
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * GLog.w(Messages.get(this, "no_magic")) -- the message log. The guard's
//     effect (the cast does not happen) is kept; the text is reachable through
//     Messages by the class chain.
//
// BUNDLE: Spell adds no save keys (Item's format is the whole item).
#pragma once

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

// Java: public abstract class Spell extends Item (Spell.java:29). Abstract in
// Java and here: onCast() is pure virtual. No registry entry (the generator
// only registers concrete Bundlables).
class Spell : public Item {
public:
	// Java (:31): public static final String AC_CAST = "CAST";
	static constexpr const char* AC_CAST = "CAST";

	// Java (:34-37): affects how strongly on-scroll talents trigger.
	float talentFactor = 1.0f;
	float talentChance = 1.0f;

	// Java's instance initializer (:39-42).
	Spell();
	~Spell() override = default;

	// Java (:45-49).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:51-65). The MagicImmune guard is real; the rest dispatches to
	// onCast().
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	// C++ hides Item's one-argument execute() by name; Java keeps both.
	using Item::execute;

	// Java (:68-70): spells are always identified.
	bool isIdentified() override;

	// Java (:73-75).
	bool isUpgradable() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:77): protected abstract void onCast(Hero hero).
	virtual void onCast(actors::hero::Hero& hero) = 0;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
