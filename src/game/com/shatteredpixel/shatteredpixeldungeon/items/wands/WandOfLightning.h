// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfLightning (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfLightning.java (215 lines):
//
//   * the class identity on DamageWand (:52);
//   * min(int) (:62-64) = 5+lvl and max(int) (:66-68) = 10+5*lvl;
//   * fx(Ballistica, Callback) (:172-198) as fx(Ballistica): the affected-chain
//     build (clear, the DwarfKing guard, affected.add(target), arc(target)) is
//     real; the Lightning/arcs/CellEmitter visuals, the Sample and the callback
//     are not ported (see LOUD STUBS below);
//   * arc(Char) (:143-170) IN FULL -- PathFinder.buildDistanceMap over
//     BArray.not(Dungeon.level.solid), the water/charge-dependent arc length,
//     the hero-only-adjacent rule and the recursive chain -- because PathFinder,
//     BArray, Dungeon.level and Actor.findChar are all ported;
//   * onZap(Ballistica) (:70-103): the affected-list filter, the per-target
//     multiplier and the damage loop. The sprite bursts/flashes are guarded
//     (Char.sprite is a null opaque pointer in the headless core);
//   * onHit(...) (:105-122): the proc chance, the power multiplier and the
//     LightningCharge prolong through the ported Buff::prolong template;
//   * the nested LightningCharge buff (:124-141): POSITIVE, DURATION,
//     icon()/tintIcon().
//
// LOUD STUBS (abort naming the missing dependency, never a silent no-op):
//   * onZap()/fx() with no argument -- the base seam dropped the Ballistica
//     parameter (Wand.h); the real bodies are the Ballistica overloads here.
//   * the wandProc() call in onZap -- Wand::wandProc is itself a base loud stub
//     (hero subclasses, TalismanOfForesight, SoulMark, GuidingLight).
//   * the damageRoll() in onZap -- DamageWand's own stub (Hero's damage range
//     and WandEmpower).
//   * the curUser death tail in onZap -- Badges, Dungeon.fail and GLog.
//   * staffFx() -- MagesStaff.StaffParticle is not ported.
//
// DIVERGENCES (documented, structural only):
//   * arcs (the Lightning.Arc list) is omitted: the Lightning effect class is
//     not ported and the list is purely visual.
//   * arc(), affected and damageMultiplier() are protected so the Probe test
//     double can drive them (Java has arc/affected private and the multiplier
//     inline). damageMultiplier(collisionPos) is exactly Java's (:82-84)
//     expression extracted.
//   * icon() returns Java's BuffIndicator.IMBUE value (55) as a local
//     constant: ui/BuffIndicator.h does not declare IMBUE yet and this wand
//     does not own that file.
//
// FIELD NAME MAP (Item.h's rule): affected has no colliding method, so it
// keeps its Java name.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfLightning extends DamageWand (:52).
class WandOfLightning : public DamageWand {
public:
	const char* javaClassName() const override;

	WandOfLightning();
	~WandOfLightning() override = default;

	// Java (:62-68). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:70-103). The base seam has no Ballistica, so the no-arg override
	// refuses and the real body is the overload.
	void onZap() override;
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:105-122). The MagesStaff parameter is reduced away by the seam.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:172-198). The Callback parameter is reduced away.
	void fx() override;
	void fx(const mechanics::Ballistica& bolt);

	// Java (:200-213). LOUD STUB: MagesStaff.StaffParticle.
	void staffFx() override;

	// Java (:124-141): public static class LightningCharge extends FlavourBuff.
	class LightningCharge;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:143-170). Private in Java; protected for the Probe tests.
	void arc(actors::Char& ch);

	// Java (:82-84), extracted: 0.4 + 0.6/affected.size(), or 1 when the
	// collision cell is water. Private inline in Java; protected for tests.
	float damageMultiplier(int32_t collisionPos);

	// Java: private ArrayList<Char> affected = new ArrayList<>(); (:58).
	// Char is Ref-owned; the list holds non-owning pointers (Java references).
	// Protected for the Probe tests.
	spd::ArrayList<actors::Char*> affected;
};

// Java (:124-141). Out of line because its base FlavourBuff must be complete.
// It is a STATIC member class in Java: no reference to the enclosing wand.
class WandOfLightning::LightningCharge : public actors::buffs::FlavourBuff {
public:
	// Java: public static float DURATION = 10f; (:130). Not final in Java; no
	// ported code assigns it, so the port keeps it constant.
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:126-128): POSITIVE.
	LightningCharge();
	~LightningCharge() override = default;

	// Java (:132-135).
	int32_t icon() override;

	// Java (:137-140): icon.hardlight(1, 1, 0).
	void tintIcon(watabou::noosa::Image& icon) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
