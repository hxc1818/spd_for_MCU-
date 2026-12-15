// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Stasis (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Stasis.java (197 lines)
//
// PORTED:
//   * INSTANCE, icon() (:55-58), desc() (:60-63), canCast()'s talent and
//     ally gate (:65-70), chargeUse() (:72-78) and onCast() (:80-119): the
//     re-activation path, the ally capture into StasisBuff, the level/scheduler
//     removal, the positive/revive-persisting buff transfer, clearTime(), the
//     Life-Link re-point and the hero turn;
//   * getStasisAlly() (:121-126);
//   * the nested StasisBuff (:128-195): POSITIVE, MANY_POWER icon, fade, the
//     act() respawn placement, the LifeLink re-point and the "ally" save key.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 66 with a comment.
//   * GameScene.add(Mob) (:164) is reproduced headlessly: Dungeon.level.mobs
//     gets the mob back and -- only with a real scene -- it is scheduled and
//     spendToWhole()'d, exactly like the Java method's scene branch.
//   * MagicMissile/Beam/Speck VFX and Sample audio are skipped; the hero's
//     sprite calls are skipped.
//   * DirectableAlly is unported: its clearDefensingPos() branch is a
//     documented no-op (no leader state exists yet).
//   * stasisAlly stays a Ref<Mob>: while the ally is stasised the buff is its
//     only owner, exactly like Java's field; act() hands it back to the level.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * the sprite/scene VFX, DirectableAlly and the GameScene fog update.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace mobs {
class Mob;
}  // namespace mobs

namespace hero {
namespace spells {

// Java: public class Stasis extends ClericSpell (:51).
class Stasis : public ClericSpell {
public:
	// Java (:128-195): public static class StasisBuff extends FlavourBuff.
	class StasisBuff;

	// Java: public static Stasis INSTANCE = new Stasis(); (:53).
	static Stasis& INSTANCE;

	Stasis() = default;
	~Stasis() override = default;

	// Java (:55-58).
	int32_t icon() override;

	// Java (:60-63).
	spd::String desc() override;

	// Java (:65-70).
	bool canCast(Hero& hero) override;

	// Java (:72-78).
	float chargeUse(Hero& hero) override;

	// Java (:80-119).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:121-126). Java returns Char (nullable): nullptr is Java's null.
	static Char* getStasisAlly();

	const messages::MessageClass* messageClass() const override;
};

// Java (:128-195). Out of line so the header only names Mob.
class Stasis::StasisBuff : public buffs::FlavourBuff {
public:
	// Java: Mob stasiasAlly; (:180) -- the ally held by the buff.
	spd::Ref<mobs::Mob> stasisAlly;

	// Java's instance initializer (:130-132): POSITIVE.
	StasisBuff();

	// Java (:134-137): BuffIndicator.MANY_POWER.
	int32_t icon() override;

	// Java (:139-143).
	float iconFadePercent() override;

	// Java (:145-148).
	spd::String desc() override;

	// Java (:150-178).
	bool act() override;

	// Java (:182-194).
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
