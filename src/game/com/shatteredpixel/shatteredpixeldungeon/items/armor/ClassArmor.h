// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ClassArmor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   ClassArmor.java (350 lines) and its non-static inner class Charger
//   (JVM binary name ...ClassArmor$Charger).
//
// PORTED:
//   * the instance initializer (:56-62): levelKnown/cursedKnown true, the
//     ABILITY default action and bones = false, plus super(5) (:67-69);
//   * activate() (:71-76) -- the Charger is created and attached;
//   * doUnequip() (:78-91) -- the charger detach once the super call succeeds
//     (Armor::doUnequip is still a loud stub, so the success branch aborts
//     there first);
//   * upgrade(Hero, Armor) (:98-144) -- the per-class construction and every
//     field copy, including the seal/glyph and identify branches;
//   * the save pair (:146-161) with Java's exact "armortier"/"charge" keys,
//     actions() (:163-171), status() (:182-185), value() (:316-319);
//   * Charger::attachTo (:323-333).
//
// LOUD STUBS (named, never silently dropped):
//   * targetingPos() (:93-96) delegates to ArmorAbility::targetedPos, itself
//     a loud stub (Ballistica).
//   * Charger::act (:335-348) stops at RingOfEnergy.rechargeSpeedMultiplier:
//     RingOfEnergy is only a generated stub without its static helpers.
//   * actionName() (:173-180) is real except that no concrete ArmorAbility is
//     ported, so hero.armorAbility is always empty in this build.
//   * execute() (:187-293): the ABILITY gates are real; the WndChooseAbility
//     window, the GLog lines and the whole TRANSFER window (WndBag selector,
//     HeroSprite, Speck, Sample, Badges) are UI-only. With no GameScene the
//     window branches do nothing, exactly like the AlchemistsToolkit policy;
//     a real scene refuses loudly.
//   * desc() (:295-314): the Dungeon.hero branch is ported up to the unported
//     ArmorAbility content; `instanceof Trinity` has no RTTI seam on
//     ArmorAbility, so it is the exact-name compare (Trinity has no
//     subclasses in the Java tree).
//
// ASSETS: image = ItemSpriteSheet.ARMOR_{WARRIOR,...} in the six subclasses is
// an unported asset constant; image_ keeps its base default (the Dagger
// policy). No hitSound is set by this class.
//
// The six concrete subclasses (Warrior/Mage/Rogue/Huntress/Duelist/Cleric
// Armor) each live in their own header next to this one.
//
// REGISTRY: the generated table keeps an unportedClass() stub for this name.
// It is abstract in Java; the generator only reads the modifier run directly
// before `class`, so it misses `abstract` in `abstract public class`, and
// Java's Bundle.newInstance() could not construct an abstract class either.
// The stub is a generator artifact, not a porting gap.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

// Java (:51): abstract public class ClassArmor extends Armor.
class ClassArmor : public Armor {
public:
	// Java (:321-349). Declared first so the Ref below names the nested type;
	// defined after the class.
	class Charger;

	// Java (:53-54): private static final String AC_ABILITY/AC_TRANSFER.
	// Public here so tests can name them without a hero; the values are the
	// save-independent action spellings.
	static constexpr const char* AC_ABILITY = "ABILITY";
	static constexpr const char* AC_TRANSFER = "TRANSFER";

	ClassArmor();
	~ClassArmor() override = default;

	// Java (:71-76).
	void activate(actors::Char* ch) override;

	// Java (:78-91).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:93-96). LOUD STUB below: ArmorAbility::targetedPos.
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:98-144). Returns the Ref Java's reference return implies.
	static spd::Ref<ClassArmor> upgrade(actors::hero::Hero& owner,
	                                   Armor& armor);

	// Java (:146-161).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:163-171).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:173-180).
	spd::String actionName(const spd::String& action,
	                       actors::hero::Hero* hero) override;

	// Java (:182-185).
	spd::String status() override;

	// Java (:187-293). PARTIAL, see the header note.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:295-314).
	spd::String desc() override;

	// Java (:316-319).
	int value() override;

	// Java (:64): private Charger charger; -- a Ref because Buff is Ref-owned
	// (Char::add takes the Ref). Private like Java.
	spd::Ref<Charger> charger_;

	// Java (:65): public float charge = 0;
	float charge = 0.0f;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:64) is private; the nested class reads it through the outer
	// pointer, so the port keeps Java's access level.
	friend class Charger;
};

// Java (:321-349): public class Charger extends Buff -- a NON-STATIC inner
// class. C++ nested classes have no implicit outer reference, so the port
// stores one explicitly (`armor_`), the same convention as
// AlchemistsToolkit::kitEnergy. The owner sets it when it creates the buff
// (ClassArmor::activate).
class ClassArmor::Charger : public actors::buffs::Buff {
public:
	// Java's implicit outer reference. A borrow: the armor owns the charger
	// (its Ref), so the charger never outlives it.
	ClassArmor* armor_ = nullptr;

	// Java (:323-333).
	bool attachTo(actors::Char& targetChar) override;

	// Java (:335-348). PARTIAL: loud stub at RingOfEnergy.
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
