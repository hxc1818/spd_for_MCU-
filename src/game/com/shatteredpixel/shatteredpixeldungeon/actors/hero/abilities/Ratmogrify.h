// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.Ratmogrify (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/Ratmogrify.java (341 lines)
//
// WHAT THIS IS: the hero's Ratmogrify armor ability and its nested
// Ratmogrify$TransmogRat mob.
//
// STRUCTURE (Talent.h's precedent): TransmogRat is a top-level C++ class named
// by its Java simple name; its save name stays "...abilities.Ratmogrify$TransmogRat".
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 50), targetingPrompt(), the
//     useRatroicEnergy flag, talents() and the Messages seams;
//   * activate(): the target/FOV guard, the self-target Ratforcements spawn
//     scan, the alignment/Mob/Rat rejection, the TransmogRat ally branch, the
//     miniboss/boss rejection, and the transform branch (TransmogRat setup,
//     position, the revive-persists buff transfer, scheduler/level removal,
//     scheduler add, and the alive/occupyCell tail).
//   * TransmogRat: setup()'s stat copy and state mapping, getOriginal(),
//     act()'s 6-turn revert, spend()'s allied timer freeze, makeAlly()'s
//     alignment/state flip and AllyBuff hand-off, the stat delegations
//     (attackSkill/drRoll/damageRoll/attackDelay/rollToDropLoot), destroy()
//     and the "original"/"allied" save keys.
//
// LOUD STUBS / SKIPPED:
//   * armor.charge/updateQuickslot -- ClassArmor is unported; the refusal is
//     deferred to the end of activate().
//   * the Ratforcements spawn loop refuses at
//     AscensionChallenge.AscensionBuffBlocker (unported), after the Rat is
//     built and its alignment/state are set.
//   * Bestiary/Notes in TransmogRat::destroy() are unported journal state and
//     refuse.
//   * GameScene.add(Mob) is done as its scheduler half (level.mobs +
//     Actor.add); the sprite half refuses only when a GameScene exists.
//   * sprite/particle/audio work and GLog messages are skipped.
//   * `ch instanceof Rat` has no -fno-rtti seam on Char: the port compares the
//     dotted class name exactly, so a Rat SUBCLASS is not recognised as a Rat
//     (documented limitation, not a silent behaviour change).
//   * targetedPos() is a SHADOW, not an override: ArmorAbility.h declares it
//     non-virtual (frozen base).
//   * TransmogRat::name() is a loud refusal: it formats the helper's "name"
//     message with original.name(), and Char::name() has no C++ member
//     (Char.h documents the omission). messageClass() is still exact.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {

// Java: public static class TransmogRat extends Mob
// (Ratmogrify.java:191-340).
class TransmogRat : public mobs::Mob {
public:
	// Java's instance initializer (:193-198): spriteClass = RatSprite (sprites
	// are unported) and firstAdded = false.
	TransmogRat();

	// Java: private Mob original; (:200) -- a strong reference in Java, so a
	// Ref here keeps the original alive exactly as the GC did.
	// Java: private boolean allied; (:201)
	// Java: private float timeLeft = 6f; (:233)
	spd::Ref<mobs::Mob> original;
	bool allied = false;
	float timeLeft = 6.0f;

	// Java (:203-223). The parameter is Java's object reference.
	void setup(const spd::Ref<mobs::Mob>& originalMob);

	// Java (:225-231).
	spd::Ref<mobs::Mob> getOriginal();

	// Java (:235-251).
	bool act() override;
	// Java (:253-257): protected in Java, a SHADOW of the non-virtual
	// Char::spend in this port.
	void spend(float time);

	// Java (:259-268).
	void makeAlly();

	// Java (:270-296).
	int32_t attackSkill(Char* target) override;
	int32_t drRoll() override;
	int32_t damageRoll() override;
	float attackDelay() override;
	void rollToDropLoot() override;

	// Java (:298-308).
	void destroy() override;

	// Java (:311-313): Messages.get(this, "name", original.name()).
	// Char::name() is not ported (Char.h), so the method is a loud refusal;
	// messageClass() still exposes the exact binary name.
	spd::String name();
	const messages::MessageClass* messageClass() const;

	// Java (:319-339).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
};

// Java: public class Ratmogrify extends ArmorAbility (Ratmogrify.java:59).
class Ratmogrify : public ArmorAbility {
public:
	// Java: public static boolean useRatroicEnergy = false; (:66) -- read by
	// Talent's HEROIC_ENERGY icon/title branch.
	inline static bool useRatroicEnergy = false;

	// Java's instance initializer: { baseChargeUse = 50f; } (:61-63).
	Ratmogrify();

	// Java (:68-71).
	spd::String targetingPrompt() override;

	// Java (:73-76). A SHADOW (see the header note).
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:186-189).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:78-179). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;
};

}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
