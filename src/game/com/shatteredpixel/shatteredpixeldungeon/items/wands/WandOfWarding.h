// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfWarding (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfWarding.java (520 lines):
//
//   * collisionProperties(int) (:64-69): a cursed wand falls back to Wand's
//     magic bolt, otherwise the bolt stops at a target only when the hero can
//     see it (PROJECTILE in the fog);
//   * execute() (:71-76): usesTargeting = cursed && cursedKnown;
//   * tryToZap() (:80-123): the ward-energy budget (sum of every Ward's tier
//     against 2+level per Wand.Charger on the hero), and the two refusal
//     branches;
//   * onZap(Ballistica) (:125-168): retarget the bolt off a non-ward char,
//     upgrade/heal an existing ward, or place a new one;
//   * onHit() (:184-203): the ward-heal proc -- needs MagesStaff's level, which
//     the base seam dropped (see the loud stub);
//   * statsDesc()/upgradeStat1()/upgradeStat2() (:215-231);
//   * the nested Ward NPC (:233-519): tier 1..6, wand level, zap count, the
//     upgrade/heal tables, defenseSkill/drRoll overrides, the magic-bolt
//     canAttack, the visible-zap/instant-zap split, the teardown after a zap,
//     the immovable/inorganic/ally setup, its immunities and the save format;
//   * the nested Ward.WardSentry (:298-299), the second Bestiary entry.
//
// LOUD STUBS / SEAMS (each names its missing dependency):
//   * Wand::onZap()/fx()/onHit() dropped Java's Ballistica/Callback/
//     MagesStaff parameters (Wand.h). onZap() refuses and the real body is
//     onZap(Ballistica); fx() refuses (MagicMissile, Sample); staffFx is
//     ported; onHit() refuses only when a Ward exists (with none its
//     loop is empty) because the staff level is unreachable.
//   * Wand::wandProc() is a base loud stub: a surviving enemy after a Ward zap
//     reaches it.
//   * Stasis.getStasisAlly() is unported. It is a hero spell with no ported
//     instance, so no stasis ally can be a Ward in this build; the branch is
//     documented and skipped.
//   * Wand.Charger has no -fno-rtti identity seam (WandOfMagicMissile.h
//     documents the base-class gap). The chargers are therefore counted
//     through their owning wands in the hero's belongings, plus this wand's
//     own charger when it is attached to the hero.
//   * GLog, Bestiary, Badges, Dungeon.fail, MagicMissile/WardParticle,
//     WardSprite/CharSprite and GameScene.updateFog are unported: message
//     logs and rendering are skipped or refused where their state exists,
//     exactly as the other Mob ports do.
//   -fno-rtti SHADOWS (documented, not overrides): Mob::doAttack(),
//     Mob::getCloser() and Mob::getFurther() are non-virtual in the frozen
//     Mob.h, so Ward's same-named methods only bind on a Ward-typed
//     expression. move() IS virtual and is overridden to the no-op Java's
//     getCloser()/getFurther() overrides produce, so wandering cannot move
//     the ward internally either.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfWarding extends Wand (:57).
class WandOfWarding : public Wand {
public:
	const char* javaClassName() const override;

	WandOfWarding();
	~WandOfWarding() override = default;

	// Java (:65-69). SHADOW of the non-virtual Wand::collisionProperties.
	int collisionProperties(int32_t target);

	// Java (:71-76).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java: private boolean wardAvailable = true; (:78). Public here so the
	// unit test can drive both onZap() branches (the WandOfFireblast rule).
	bool wardAvailable = true;

	// Java (:80-123). SHADOW of the non-virtual Wand::tryToZap.
	bool tryToZap(actors::hero::Hero* owner, int32_t target);

	// Java (:125-168). Base seam: Wand::onZap() dropped the bolt parameter.
	void onZap() override;
	// The Java body, reachable through the ported Ballistica.
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:170-182). Base seam: the visuals are unported.
	void fx() override;

	// Java (:184-203). The MagesStaff parameter is reduced away by the seam.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:205-213). Purple motes drifting slowly outward.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// Java (:215-221).
	spd::String statsDesc() override;

	// Java (:223-231).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;

	// Java (:233-519): public static class Ward extends NPC.
	class Ward;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: GameScene.add(ward, 1f) + Dungeon.level.occupyCell(ward). The M1
	// scene has no addMob(); the GameScene.add(Mob) body is reproduced here
	// (the WandOfRegrowth::addLotus convention).
	void addWard(const spd::Ref<Ward>& ward);
};

// Java (:233-519). Out of line: nested classes are defined after the
// enclosing class (the Wand::PlaceHolder rule).
class WandOfWarding::Ward : public actors::mobs::npcs::NPC {
public:
	Ward();
	~Ward() override = default;

	// Java: public int tier = 1; (:235)
	int32_t tier = 1;
	// Java: private int wandLevel = 1; (:236). Public here: the enclosing
	// class and the unit test read it, and C++ gives an enclosing class no
	// access to a nested class's private members.
	int32_t wandLevel = 1;
	// Java: public int totalZaps = 0; (:238)
	int32_t totalZaps = 0;

	// Java (:252-255). Char::name() is not ported, so this is a fresh method
	// (the Mimic::name() convention).
	spd::String name();

	// Java (:257-296). The parameter is renamed lvl: Java's `wandLevel`
	// parameter shadows the field, which C++ forbids here.
	void upgrade(int32_t lvl);

	// Java (:298-299): public static class WardSentry extends Ward{}.
	class WardSentry;

	// Java (:301-338).
	void wandHeal(int32_t lvl);
	void wandHeal(int32_t lvl, float healFactor);

	// Java (:340-346).
	int32_t defenseSkill(actors::Char* attacker) override;

	// Java (:348-356).
	int32_t drRoll() override;

	// Java (:358-361).
	bool canAttack(actors::Char* attacker) override;

	// Java (:363-373). SHADOW: Mob::doAttack is non-virtual (see the header).
	bool doAttack(actors::Char* attacker);

	// Java: private void zap() (:375-409). Public here so the unit test can
	// drive the attack without the sprite-dependent doAttack() split.
	void zap();

	// Java (:411-414).
	void onZapComplete();

	// Java (:416-424). SHADOWS of the non-virtual Mob methods.
	bool getCloser(int32_t target);
	bool getFurther(int32_t target);

	// Java (:426-431) is sprite()-only (WardSprite::linkVisuals); the sprite
	// package is unported, so Mob::sprite()'s loud refusal is inherited.

	// Java (:433-438).
	void updateSpriteState() override;

	// Java (:440-445).
	void destroy() override;

	// Java (:447-450). Char::canInteract is not ported: a fresh seam.
	bool canInteract(actors::Char* c);

	// Java (:452-475). NPC::interact is the port's seam.
	bool interact(actors::Char* c) override;

	// Java (:477-489).
	spd::String description() override;

	// Java (:499-518).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java's getCloser()/getFurther() always return false, so a ward never
	// moves. The port's Mob::getCloser is non-virtual, so this override of the
	// virtual Char::move is what actually keeps the wandering state still.
	void move(int step, bool travelling) override;

	// A Ward owns no belongings; Char::act() asks every IMMOVABLE char to
	// throw theirs and the base port refuses. This restores Java's empty loop
	// (the WandOfRegrowth::Lotus::throwItems precedent).
	void throwItems() override;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	// Virtual: WardSentry links its own name in front of this chain.
	virtual const messages::MessageClass* messageClass() const;

private:
	// Java indexes boolean[] fieldOfView unchecked; the port refuses out of
	// range instead of reading out of bounds.
	bool fieldOfViewAt(int32_t cell) const;
};

// Java (:298-299). Nested two levels deep: the binary name carries two '$'.
class WandOfWarding::Ward::WardSentry : public WandOfWarding::Ward {
public:
	WardSentry();
	~WardSentry() override = default;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
