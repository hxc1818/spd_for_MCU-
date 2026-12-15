// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. ClericSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/ClericSpell.java (240 lines)
//
// PORTED:
//   * the abstract onCast() (:42);
//   * chargeUse()'s default 1 (:44-46), canCast()'s default true (:48-50);
//   * name()/shortDesc()/desc() (:52-62) through the Messages text layer;
//   * usesTargeting()/targetingFlags()/icon() defaults (:64-74);
//   * onSpellCast() (:76-102): Invisibility.dispel(), the Satiated Spells
//     barrier, tome.spendCharge(), Talent.onArtifactUsed(), the Paladin
//     HolyWeapon/HolyWard extensions and the Ascended Form hook;
//   * getSpellList() (:104-207) and getAllSpells() (:209-239) for every spell
//     class that exists in this worktree.
//
// REPRESENTATION DECISIONS:
//   * ClericSpell is standalone in Java (it extends nothing). Here it is a
//     plain polymorphic class with a virtual destructor; it is NOT a
//     Bundlable and has no registry entry, exactly like Java.
//   * The spell singletons (`public static final X INSTANCE`) are static
//     references initialised in each .cpp from a function-local static, so
//     the Java spelling `HolyWeapon.INSTANCE` keeps working while the
//     initialisation order stays well defined.
//   * getSpellList()/getAllSpells() return borrowed pointers: every element
//     is one of those process-lifetime singletons, exactly like Java's
//     references into the static fields.
//   * Messages.get(this, ...) keys off the runtime class, which -fno-rtti
//     answers with the virtual messageClass() chain (see Messages.h).
//   * HeroIcon is UI-only. icon() returns the Java constant's numeric id with
//     a comment (ClericSpell's default is HeroIcon.NONE = 127).
//
// UNPORTED DEPENDENCIES / TODOs (each named at its call site in the .cpp):
//   * PowerOfMany.getPoweredAlly() and LifeLinkSpell$LifeLinkSpellBuff in
//     onSpellCast();
//   * AscendedForm$AscendBuff (spellCasts / incShield) in onSpellCast();
//   * the spell classes that belong to other workers or batches
//     (ShieldOfLight, RecallInscription, Sunray, Radiance, Smite,
//     MnemonicPrayer, LayOnHands, WallOfLight, Judgement, MindForm,
//     SpiritForm, LifeLinkSpell, Stasis): their getSpellList()/
//     getAllSpells() entries are TODO comments until those classes land.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
namespace artifacts {
class HolyTome;
}  // namespace artifacts
}  // namespace items

namespace actors {
namespace hero {

class Hero;

namespace spells {

// Java: public abstract class ClericSpell (:40).
class ClericSpell {
public:
	// Java (:73-74): HeroIcon.NONE. HeroIcon is UI-only; NONE is its id 127.
	static constexpr int32_t HERO_ICON_NONE = 127;

	ClericSpell() = default;
	virtual ~ClericSpell() = default;

	// Java (:42): public abstract void onCast(HolyTome tome, Hero hero);
	virtual void onCast(items::artifacts::HolyTome& tome, Hero& hero) = 0;

	// Java (:44-46).
	virtual float chargeUse(Hero& hero);

	// Java (:48-50).
	virtual bool canCast(Hero& hero);

	// Java (:52-54).
	virtual spd::String name();
	// Java (:56-58).
	virtual spd::String shortDesc();
	// Java (:60-62).
	virtual spd::String desc();

	// Java (:64-66).
	virtual bool usesTargeting();
	// Java (:68-70).
	virtual int32_t targetingFlags();

	// Java (:72-74).
	virtual int32_t icon();

	// Java (:76-102).
	void onSpellCast(items::artifacts::HolyTome& tome, Hero& hero);

	// Java (:104-207).
	static spd::ArrayList<ClericSpell*> getSpellList(Hero& cleric,
	                                                 int32_t tier);

	// Java (:209-239).
	static spd::ArrayList<ClericSpell*> getAllSpells();

	// -fno-rtti Messages seam: the binary name plus superclass chain that
	// Messages.get(this, key) walks. ClericSpell is not a Bundlable, so this
	// is its only identity seam; concrete spells link their own name onto it.
	virtual const messages::MessageClass* messageClass() const;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
