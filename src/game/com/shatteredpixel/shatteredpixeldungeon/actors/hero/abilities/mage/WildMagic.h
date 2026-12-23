// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.WildMagic (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/mage/WildMagic.java (268 lines)
//
// WHAT THIS IS: the Mage's Wild Magic armor ability and its nested
// WildMagic$WildMagicTracker buff.
//
// STRUCTURE (Talent.h's precedent): WildMagicTracker is a top-level C++
// class named by its Java simple name; its save name stays
// "...mage.WildMagic$WildMagicTracker".
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 25), targetingPrompt(), talents() and
//     the Messages seams;
//   * activate()'s target guards and the whole wand-selection algorithm:
//     collecting Wand instances from the hero's belongings, the shuffle,
//     the per-shot charge cost (0.5 * 0.67^Conserved Magic), the charge
//     filter, the max-wand cap (4 + Fire Everything), the second/third shot
//     lists and their shuffles;
//   * zapWand()'s structure up to the wand effect, afterZap()'s charge
//     arithmetic and the tracker/Invisibility/turn tail.
//
// LOUD STUBS / SKIPPED:
//   * zapWand() now calls the real Wand::fx(bolt, callback) (Wave 60; the
//     port-only no-arg overload is deleted). The callback runs onZap() and
//     the WondrousResin extra-curse roll; its Java Delayer timing branch is
//     skipped (the sprite animation is unported), so the completion body runs
//     synchronously, exactly like Wand$Zapper's callback. The cursed branch
//     runs CursedWand::cursedZap with the same synchronous callback.
//   * afterZap()'s VFX Actor scheduling is real: the anonymous Actor is the
//     nested ZapActor (actPriority VFX_PRIO-1, then zapWand + remove), and
//     hero.next() follows. The Java Delayer timing branch is skipped.
//   * hero.sprite.zap(cell) is a sprite call, skipped.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/java_list.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace mage {

// Java: public static class WildMagicTracker extends FlavourBuff{}
// (WildMagic.java:133).
class WildMagicTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public class WildMagic extends ArmorAbility (WildMagic.java:49).
class WildMagic : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 25f; } (:51-53).
	WildMagic();

	// Java (:55-58).
	spd::String targetingPrompt() override;

	// Java (:264-267).
	// Java (:260): HeroIcon::WILD_MAGIC.
	int32_t icon() override;

	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:60-131). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

private:
	// Java: Actor wildMagicActor = null; (:135)
	spd::Ref<Actor> wildMagicActor;

	// Java's anonymous Callback classes in zapWand() (:147-211). Nested so
	// they can call the private afterZap(), exactly like Java's inner
	// classes; defined in the .cpp.
	class ZapFxCallback;
	class ResinAfterZapCallback;
	class CursedFxCallback;
	// Java's anonymous Actor in afterZap() (:231-243). Nested for the same
	// reason (it calls the private zapWand()).
	class ZapActor;

	// Java: private void zapWand(ArrayList<Wand>, Hero, int) (:137-216).
	void zapWand(spd::ArrayList<spd::Ref<items::wands::Wand>> wands,
	             Hero& hero, int32_t cell);
	// Java: private void afterZap(Wand, ArrayList<Wand>, Hero, int)
	// (:218-257).
	void afterZap(spd::Ref<items::wands::Wand> cur,
	              spd::ArrayList<spd::Ref<items::wands::Wand>>& wands,
	              Hero& hero, int32_t target);
};

}  // namespace mage
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
