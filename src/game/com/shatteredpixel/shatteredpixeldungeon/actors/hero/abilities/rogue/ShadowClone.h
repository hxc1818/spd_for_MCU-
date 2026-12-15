// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.rogue.ShadowClone (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/rogue/ShadowClone.java (414 lines)
//
// WHAT THIS IS: the Rogue's Shadow Clone armor ability and its nested
// ShadowClone$ShadowAlly NPC.
//
// STRUCTURE (Talent.h's precedent): ShadowAlly is a top-level C++ class named
// by its Java simple name; its save name stays "...rogue.ShadowClone$ShadowAlly".
// ShadowAlly extends NPC because its Java superclass DirectableAlly extends
// NPC and DirectableAlly itself is unported. The parts of DirectableAlly that
// ShadowAlly calls (the directing state and directTocell/defendPos/followHero/
// targetChar/aggro) are inlined in ShadowAlly and documented as such; its
// custom Wandering/Hunting AiStates are NOT ported.
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 35), targetingPrompt()'s ally
//     conditional, chargeUse() (free while the clone exists), talents() and
//     the Messages seams;
//   * activate(): the spawn-point scan over NEIGHBOURS8, the ally spawn
//     (constructor, position, scheduler add), ShadowAlly::appear,
//     Invisibility.dispel and spendAndNext; the directing branch calls
//     directTocell().
//   * ShadowAlly: both constructors (the PERFECT_COPY HP bonus and
//     defenseSkill), act(), attackSkill(), damageRoll() (Shadow Blade
//     bonus), attackProc()/defenseProc() (weapon/armor procs with CLONED_ARMOR),
//     drRoll(), glyphLevel(), speed() (double step while returning), the
//     directing helpers, interact()'s warp swap, and the "def_skill" save key.
//
// LOUD STUBS / SKIPPED:
//   * armor.charge/updateQuickslot -- ClassArmor is unported; the refusal is
//     deferred to the end of the spawn branch.
//   * ShadowSprite and every sprite/particle/audio call -- skipped.
//   * canInteract() refuses: Char.canInteract is not ported at all.
//   * useTargeting() is a SHADOW, not an override: ArmorAbility.h declares it
//     non-virtual (frozen base).
//   * Dungeon.observe() is a loud stub in this build; GameScene.updateFog()
//     after it is rendering-only and skipped.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace rogue {

// Java: public static class ShadowAlly extends DirectableAlly
// (ShadowClone.java:144-343).
class ShadowAlly : public mobs::npcs::NPC {
public:
	// Java's instance initializer (:146-154) and the two constructors
	// (:156-169).
	ShadowAlly();
	explicit ShadowAlly(int32_t heroLevel);

	// Java (:171-180).
	bool act() override;

	// Java (:200-203).
	int32_t attackSkill(Char* target) override;

	// Java (:205-215).
	int32_t damageRoll() override;

	// Java (:217-226).
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java (:228-237).
	int32_t drRoll() override;

	// Java (:239-246).
	int32_t glyphLevel(const char* glyphClassName) override;

	// Java (:248-257).
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java (:259-271).
	float speed() override;

	// Java (:273-282). Char.canInteract is unported: the method refuses.
	bool canInteract(Char* c);

	// Java (:284-312) and the private appear() (:314-328).
	bool interact(Char* c) override;
	static void appear(Char& ch, int32_t pos);

	// Java (:182-198): the DirectableAlly directing API with its GLog lines
	// skipped. Inlined from the unported base, see the header note.
	void defendPos(int32_t cell);
	void followHero();
	void targetChar(Char* ch);
	void directTocell(int32_t cell);
	// Java DirectableAlly.aggro (a SHADOW of the non-virtual Mob::aggro).
	void aggro(Char* ch);

	// Java (:330-342): DEF_SKILL = "def_skill".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	// The unported DirectableAlly state ShadowAlly reads (speed()).
	int32_t defendingPos = -1;
	bool movingToDefendPos = false;
};

// Java: public class ShadowClone extends ArmorAbility (ShadowClone.java:57).
class ShadowClone : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 35f; } (:73-75).
	ShadowClone();

	// Java (:59-66).
	spd::String targetingPrompt() override;

	// Java (:68-71). A SHADOW (see the header note).
	bool useTargeting();

	// Java (:77-84).
	float chargeUse(Hero& hero) override;

	// Java (:130-133).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:86-123). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

private:
	// Java (:135-142).
	static ShadowAlly* getShadowAlly();
};

}  // namespace rogue
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
