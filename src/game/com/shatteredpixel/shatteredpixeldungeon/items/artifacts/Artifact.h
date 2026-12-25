// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// Artifact (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/Artifact.java (323 lines)
// kept MINIMAL: only the members CloakOfShadows actually needs.
//
// PORTED:
//   * the state fields (:45-64): passiveBuff/activeBuff, exp, levelCap,
//     charge, partialCharge, chargeCap, cooldown;
//   * doEquip(Hero) (:66-96) -- the cannot-wear-two check, the VaultLevel
//     gate for non-unique artifacts, then super.doEquip() + identify();
//   * activate(Char) (:98-105) and doUnequip(Hero,boolean,boolean)
//     (:107-123);
//   * isUpgradable()/visiblyUpgraded()/buffedVisiblyUpgraded()/buffedLvl()
//     (:125-144), transferUpgrade(int) (:146-149) and resetForTrinity(int)
//     (:151-156);
//   * passiveBuff()/activeBuff() (:251-255), charge(Hero,float) (:257-259)
//     and rechargeSpeedMultiplier(Char) (:261-273);
//   * status() (:196-223) -- the charge display, the only public charge seam;
//   * the Bundle pair (:303-322) with Java's exact keys;
//   * ArtifactBuff's attachTo() (:277-287) and isCursed() (:293-295) plus its
//     -fno-rtti identity seams.
//
// FIELD NAME MAP (Java names a field and a method identically; C++ cannot --
// the field gets the underscore, the method keeps the Java name, Item.h's
// rule):
//
//   Java field          C++ field          Java method that forced it
//   Buff passiveBuff    passiveBuff_       ArtifactBuff passiveBuff()
//   Buff activeBuff     activeBuff_        ArtifactBuff activeBuff()
//   int charge          charge_            void charge(Hero, float)
//
// DELIBERATELY NOT PORTED (no CloakOfShadows caller; documented, not silently
// dropped):
//   * artifactProc() (:158-180), info() (:182-194), random() (:225-234),
//     value() (:236-248);
//   * ArtifactBuff::itemLevel()/charge() (:289-291, :297-299) -- nothing in
//     the ported tree calls them yet. isCursed() (:293-295) IS ported: it reads
//     the outer Artifact's Item.cursed through `artifact_`.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * doEquip()'s VaultLevel test is Java's `Dungeon.level instanceof
//     VaultLevel`, spelled as the exact class-name comparison (VaultLevel has
//     no subclasses; the EscapeCrystal/Burning precedent). A null level is not
//     a vault, exactly like Java.
//   * doUnequip() reaches EquipableItem::doUnequip(), ported in Wave 58, so
//     the success branch of Artifact::doUnequip and CloakOfShadows::doUnequip
//     runs, and KindofMisc::doUnequip clears the artifact slot.
//   * rechargeSpeedMultiplier(): the generated RingOfEnergy has its
//     CHRG_FACTOR constant but not the static helper (no C++ caller). The
//     helper's whole body is Ring::getBuffedBonus(target, Energy.class) fed
//     into that constant (RingOfEnergy.java:37-45), so it is evaluated here
//     exactly; with no Energy buff attached the factor is 1. The
//     Hero/LIGHT_CLOAK branch is real.
//   * ArtifactBuff::attachTo() reads Dungeon.hero, which is a Ref here; the
//     loading-delay branch is exact.
//
// OWNERSHIP: Artifact is an Item (Ref-owned, see Item.h); its buffs are
// spd::Ref<ArtifactBuff> because Buff is Ref-owned (Buff.h).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

class Artifact : public KindofMisc {
public:
	Artifact();
	~Artifact() override = default;

	// Java (:275-301). Declared first so the Refs below name the nested type.
	class ArtifactBuff;

	// Java (:66-96): the cannot-wear-two check, the VaultLevel gate and
	// identify() after a successful super.doEquip().
	bool doEquip(actors::hero::Hero* hero) override;

	// Java (:98-105).
	void activate(actors::Char* ch) override;

	// Java (:107-123).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:125-128).
	bool isUpgradable() override;

	// Java (:130-144).
	// C++ SHADOW, not an override: Item::visiblyUpgraded() and
	// buffedVisiblyUpgraded() are non-virtual in the frozen Item.h, so a call
	// through Item* binds Item's body while a call through Artifact*/a
	// concrete artifact binds these. buffedLvl() IS virtual.
	int visiblyUpgraded();
	int buffedVisiblyUpgraded();
	int buffedLvl() override;

	// Java (:146-149): transfers upgrades from another artifact; the
	// transferred level is on the same 0..10 display scale as
	// visiblyUpgraded().
	void transferUpgrade(int transferLvl);

	// Java (:151-156): Trinity's spirit-form reset -- set the raw level from
	// the 0..10 display level, pin exp so the artifact cannot level, refill
	// charge and clear cooldown.
	void resetForTrinity(int visibleLevel);

	// Java (:251-255). Base bodies return null; a concrete artifact overrides.
	virtual spd::Ref<ArtifactBuff> passiveBuff();
	virtual spd::Ref<ArtifactBuff> activeBuff();

	// Java (:257-259): no-op by default.
	virtual void charge(actors::hero::Hero* target, float amount);

	// Java (:261-273).
	static float rechargeSpeedMultiplier(actors::Char& target);

	// Java (:196-223): charge/chargeCap/cooldown as the quickslot text.
	// Java returns null for "nothing to show"; the port returns the EMPTY
	// String (Item::status's convention).
	spd::String status() override;

	// Java (:303-322).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:45-46).
	spd::Ref<ArtifactBuff> passiveBuff_;
	spd::Ref<ArtifactBuff> activeBuff_;

	// Java (:51-53).
	int32_t exp = 0;
	int32_t levelCap = 0;

	// Java (:56-61). charge is charge_ (see FIELD NAME MAP).
	int32_t charge_ = 0;
	float partialCharge = 0.0f;
	int32_t chargeCap = 0;

	// Java (:64).
	int32_t cooldown = 0;
};

// Java (:275-301), out of line so Artifact is complete when its bodies name it.
// The Java inner class has an implicit outer reference; the port keeps none
// for the members that do not need it, but `cursed` in isCursed() IS the
// enclosing Artifact's Item.cursed, so Artifact::activate() hands the owner
// over (`artifact_`, the same explicit-borrow pattern SkeletonKey's key_ uses).
class Artifact::ArtifactBuff : public actors::buffs::Buff {
public:
	// The implicit outer reference, set by Artifact::activate(). A buff built
	// directly (registry, tests) has none and isCursed() refuses loudly.
	Artifact* artifact_ = nullptr;

	// Java (:277-287): the super attach, then the loading-delay branch.
	bool attachTo(actors::Char& target) override;

	// Java (:293-295): target.buff(MagicImmune.class) == null && cursed.
	bool isCursed();

	// Java (:297-299): charge(hero, amount) forwarding to enclosing Artifact.
	void charge(actors::hero::Hero* heroTarget, float amount);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
