// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyLance (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/HolyLance.java (191 lines)
//
// PORTED:
//   * INSTANCE, icon() (:56-59), desc() (:61-66), canCast() (:68-73) with the
//     LanceCooldown gate, chargeUse() = 3 (:75-78), targetingFlags() =
//     PROJECTILE (:80-83);
//   * onTargetSelected() (:85-154): the Ballistica aim, the self-target
//     guard, the enemy strike (damage range, UNDEAD/DEMONIC max roll,
//     Illuminated when still active, the hero's turn, onSpellCast() and the
//     cooldown) and the empty-cell branch (pressCell, the same tail);
//   * the nested HolyLanceVFX (:156-175) and LanceCooldown (:177-190).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 51 with a comment.
//   * MissileSprite is VFX; its callback body runs immediately, exactly like
//     TargetedSpell::fx's callback.
//   * Hero.heroDamageIntRange is reproduced locally: the ThirteenLeafClover
//     branch is unported but its chance is 0 without the trinket, so the
//     Random.Float() draw is kept and the branch is unreachable.
//   * HolyLanceVFX's glowing()/emitter() are ported (ItemSprite::Glowing and
//     Emitter/SparkParticle exist); the image id stays an asset seam.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, QuickSlotButton, Sample/Assets audio with their RNG pitch
//     draws, MissileSprite/Splash VFX, hero.sprite calls and CharSprite burst.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class HolyLance extends TargetedClericSpell (:52).
class HolyLance : public TargetedClericSpell {
public:
	// Java (:156-175): public static class HolyLanceVFX extends Item.
	class HolyLanceVFX;
	// Java (:177-190): public static class LanceCooldown extends FlavourBuff.
	class LanceCooldown;

	// Java: public static final HolyLance INSTANCE (:54).
	static HolyLance& INSTANCE;

	HolyLance() = default;
	~HolyLance() override = default;

	// Java (:56-59).
	int32_t icon() override;

	// Java (:61-66).
	spd::String desc() override;

	// Java (:68-73).
	bool canCast(Hero& hero) override;

	// Java (:75-78).
	float chargeUse(Hero& hero) override;

	// Java (:80-83).
	int32_t targetingFlags() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:85-154).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;
};

// Java (:156-175). A missile VFX item: its image is an asset id (omitted in
// the headless port, like every other image), while the glowing colour and the
// spark-pouring emitter are real now that ItemSprite::Glowing and
// Emitter/SparkParticle are ported.
class HolyLance::HolyLanceVFX : public items::Item {
public:
	HolyLanceVFX();
	~HolyLanceVFX() override = default;

	// Java (:162-165): a white glow with a 0.1 period. Fully qualified:
	// inside actors::hero::spells, `sprites` would name actors::sprites.
	const spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
		ItemSprite::Glowing*
		glowing() const override;

	// Java (:167-174): a spark pour over a 5x5 offset, not filling the target.
	watabou::noosa::particles::Emitter* emitter() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:177-190).
class HolyLance::LanceCooldown : public buffs::FlavourBuff {
public:
	// Java (:179-182): BuffIndicator.TIME.
	int32_t icon() override;

	// Java (:184-187): icon.hardlight(0.67f, 0.67f, 0f).
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:189).
	float iconFadePercent() override;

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
