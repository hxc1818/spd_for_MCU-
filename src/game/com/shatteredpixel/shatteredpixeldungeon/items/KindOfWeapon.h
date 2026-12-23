// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// KindOfWeapon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   KindOfWeapon.java (293 lines)
// for the mechanical core shared by every weapon:
//
//   * the hit-sound fields (:46-47) -- pitch is a real float; the sound id is
//     an unported asset constant (see below);
//   * isEquipped() (:94-97), timeToEquip() (:101-103) with the swift-equip
//     static, min()/max() (:234-243), the abstract min(int)/max(int),
//     damageRoll() (:245-251), accuracyFactor()/delayFactor()/reachFactor()
//     (:253-263), canReach() (:265-279), defenseFactor()/proc() (:281-287);
//   * doEquip() (:105-159), equipSecondary() (:161-206) and doUnequip()
//     (:208-232): the hero/belongings slot rules, the cursed and holy-
//     intuition gates, the swift-equip cooldown and the quickslot updates.
//     The GLog messages are real; the sprite/window tails are seams.
//   * execute() (:49-92): the Champion target-selection window is still a
//     LOUD STUB (WndOptions callback flow); every other subclass falls
//     through to EquipableItem::execute().
//
// ASSETS: hitSound is Assets.Sounds.HIT in Java. By the port's asset-gap
// convention the FIELD keeps the empty string as "not overridden" (the many
// weapon headers document that), and hitSound() substitutes Java's default HIT
// when it is empty -- never a silent no-op. hitSoundPitch is real data.
//
// REGISTRY: the generated table keeps an unportedClass() stub for this name.
// It is abstract in Java; the generator only reads the modifier run directly
// before `class`, so it misses `abstract` in `abstract public class`, and
// Java's Bundle.newInstance() could not construct an abstract class either.
// The stub is a generator artifact, not a porting gap.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class KindOfWeapon : public EquipableItem {
public:
	// Java (:46-47): protected String hitSound = Assets.Sounds.HIT;
	// protected float hitSoundPitch = 1f;
	// The FIELD is hitSound_ because C++ cannot also have the method
	// hitSound(float) (Buff's field/method rule). The empty default is the
	// asset-gap sentinel; hitSound() falls back to Java's HIT (see above).
	spd::String hitSound_;
	float hitSoundPitch = 1.0f;

	// Java (:49-92). The Champion branch opens the ported WndOptions
	// primary/secondary window; everything else falls through to
	// EquipableItem::execute().
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:94-97). Null hero -> false (Java's first conjunct); otherwise
	// the equipped weapon or second weapon identity test.
	bool isEquipped(actors::hero::Hero* hero) override;

	// Java (:101-103).
	float timeToEquip(actors::hero::Hero* hero) override;

	// Java (:105-159). Fully ported; the only seam is the sprite/audio tail
	// inside equipCursed (a headless hero has no sprite).
	bool doEquip(actors::hero::Hero* hero) override;

	// Java (:161-206). The dual-wield slot rules: detaches, unequips the old
	// second weapon, installs this one, and applies the same cursed / swift-
	// equip / quickslot bookkeeping as doEquip().
	bool equipSecondary(actors::hero::Hero* hero);

	// Java (:208-232). Clears the second-weapon slot before the super call so
	// a full inventory can still take the item, and clears the primary slot
	// afterwards when this was not the second weapon.
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;
	// Java's final doUnequip(Hero, boolean) overload is inherited; the
	// override above would hide it in C++, so the overload set is re-exposed
	// exactly like Java's inheritance does.
	using EquipableItem::doUnequip;

	// Java (:234-243).
	int min();
	int max();
	virtual int min(int32_t lvl) = 0;
	virtual int max(int32_t lvl) = 0;

	// Java (:245-251). Fully ported: Hero.heroDamageIntRange for a Hero,
	// Random.NormalIntRange otherwise.
	virtual int damageRoll(actors::Char* owner);

	// Java (:253-263).
	virtual float accuracyFactor(actors::Char* owner, actors::Char* target);
	virtual float delayFactor(actors::Char* owner);
	virtual int reachFactor(actors::Char* owner);

	// Java (:265-279). Fully ported over the ported Level/PathFinder; a null
	// Dungeon.level or owner is Java's NPE and aborts loudly.
	virtual bool canReach(actors::Char* owner, int32_t target);

	// Java (:281-287).
	virtual int defenseFactor(actors::Char* owner);
	virtual int proc(actors::Char* attacker, actors::Char* defender,
	                 int damage);

	// Java (:289-291). Plays the weapon's hit sound at pitch * hitSoundPitch;
	// an unset hitSound_ means Java's field default HIT (see the header note).
	virtual void hitSound(float pitch);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:99): private static boolean isSwiftEquipping = false;
	static bool isSwiftEquipping;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
