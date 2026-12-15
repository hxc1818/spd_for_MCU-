// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.Feint (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/duelist/Feint.java (280 lines).
//
// WHAT THIS IS: the Duelist armor ability that dashes to an adjacent free
// tile and leaves a one-hit afterimage behind, confusing the enemies that
// attack it.
//
// STRUCTURE: the Java nested helpers $AfterImage and $AfterImage$FeintConfusion
// are TOP-LEVEL C++ classes in this namespace named by their Java simple names
// (the Talent.h precedent for Java Outer$Inner): AfterImage and
// FeintConfusion. Every javaClassName()/messageClass() string keeps the exact
// '$' JVM binary name.
//
// PORTED IN FULL (headless):
//   * Feint: baseChargeUse 35, targetingPrompt(), useTargeting() (C++ shadow,
//     see below), the validation of activate() (adjacency, rooted, solid/
//     occupied) and its synchronous tail -- hero.busy(), hero.spend(1f), the
//     AfterImage creation plus GameScene.add's scheduler half, syncToHero,
//     and the mob aggro loop;
//   * AfterImage: the full instance initializer (spriteClass name,
//     defenseSkill 0, IMMOVABLE, ALLY, PASSIVE, HP/HT 1, HERO_PRIO+1,
//     BlobImmunity set), name()/description() (both empty), canInteract(),
//     syncToHero(), the empty damage() override, add() (always false),
//     act()'s destroy, and defenseSkill()'s confusion + Feigned Retreat/
//     Expose Weakness/Counter Ability buffs;
//   * FeintConfusion: Java's empty FlavourBuff.
//
// ORDERING NOTE: hero.sprite.jump(...) is a sprite animation whose callback
// carries real state (Door.leave, hero.pos = target, occupyCell,
// Invisibility.dispel, hero.next). The sprite is unported; following the
// RipperDemon precedent the callback body is run, but after activate()'s
// synchronous statements so the collapse preserves Java's order for
// everything that runs synchronously (documented in the .cpp).
//
// LOUD, DOCUMENTED STUBS:
//   * activate() stops at `armor.charge -= chargeUse(hero)` (ClassArmor is
//     unported and never dereferenced); Item.updateQuickslot() is
//     rendering-only and unreachable after it.
//   * the purely visual afterimage attack (TargetHealthIndicator,
//     Delayer, sprite.attack) is skipped -- no headless state.
//   * AfterImage::sprite() refuses loudly: AfterImageSprite (a MirrorSprite)
//     is unported.
//   * AfterImage::act()'s sprite.die() is skipped for the null headless
//     sprite and refuses for a real one; defenseSkill()'s sprite.showLost()
//     does the same.
//   * icon() is NOT declared: Java returns the unported HeroIcon.FEINT, so
//     the inherited ArmorAbility::icon() loud stub is the port's answer.
//   * useTargeting() and targetedPos() are C++ SHADOWS, not overrides: the
//     frozen ArmorAbility.h declares both non-virtual (SpiritHawk.h
//     documents the same divergence).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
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
namespace duelist {

// Java: public class Feint extends ArmorAbility (Feint.java:56).
class Feint : public ArmorAbility {
public:
	// Java's instance initializer (:58-60): baseChargeUse = 35f.
	Feint();

	// Java (:67-69): always false. C++ SHADOW of the non-virtual
	// ArmorAbility method (see the header note).
	bool useTargeting();

	// Java (:71-74).
	spd::String targetingPrompt() override;

	// Java (:76-79): return dst unchanged. C++ SHADOW, see the header note.
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:81-153). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:155-158), declaration order.
	std::vector<Talent> talents() override;

	const messages::MessageClass* messageClass() const override;

	// Java's getClass().getName() for a concrete ability. ArmorAbility's body
	// returns the ABSTRACT base's name, so a concrete port must override it or
	// its saves would carry "...ArmorAbility" and not restore.
	const char* javaClassName() const override;
};

// Java: public static class AfterImage extends Mob (Feint.java:160-279).
class AfterImage : public mobs::Mob {
public:
	// Java's instance initializer (:162-175).
	AfterImage();

	// Java (:177-180) / (:182-185): both empty, it should not be examinable.
	// Char::name() is not ported, so name() is a fresh virtual, not an
	// override.
	virtual spd::String name();
	spd::String description() override;

	// Java (:187-190): never interactable. Char::canInteract is not ported.
	bool canInteract(Char* c);

	// Java (:199-203).
	void syncToHero(Hero& hero);

	// Java (:205-208): the afterimage takes no damage.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java (:210-230).
	int32_t defenseSkill(Char* enemy) override;

	// Java (:232-235): refuses every buff.
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java (:241-246) -- LOUD STUB, see the header note.
	sprites::CharSprite* sprite() override;

	const char* javaClassName() const override;

protected:
	// Java (:192-197): destroys itself, then the sprite death.
	bool act() override;
};

// Java: public static class AfterImage$FeintConfusion extends FlavourBuff
// (Feint.java:248-250).
class FeintConfusion : public buffs::FlavourBuff {
public:
	FeintConfusion() = default;
	~FeintConfusion() override = default;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace duelist
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
