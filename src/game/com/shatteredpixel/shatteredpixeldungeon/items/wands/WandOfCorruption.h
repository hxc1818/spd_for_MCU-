// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfCorruption (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfCorruption.java (284 lines):
//
//   * the class identity on Wand (:79);
//   * the two weighted debuff tables (:89-124) -- MINOR_DEBUFF_WEAKEN = 1/4f,
//     MAJOR_DEBUFF_WEAKEN = 1/2f and the HashMap<Class<? extends Buff>, Float>
//     entries, with every 0f entry kept (they matter to the resistance
//     scaling even though chances() never picks them);
//   * onZap(Ballistica) (:126-193): the DwarfKing badge line, the corrupting
//     power, the per-enemy resistance (Mimic/Statue by depth, Piranha/Bee by
//     half depth, Wraith divided by 5, Swarm's forced minimum), the health
//     ratio factor, the per-debuff resistance reduction, the cannot-re-
//     corrupt override, and the corrupt-vs-debuff split;
//   * debuffEnemy() (:195-220): skip already-attached and immune entries,
//     weighted pick, apply for 6+3*level turns, escalate a tier when empty;
//   * corruptEnemy() (:222-236): the already-corrupted guard, the Corruption
//     path (heal, then AllyBuff.affectAndLoot) and the Doom fallback;
//   * onHit(MagesStaff) (:238-252): the proc chance and the Amok prolong;
//   * upgradeStat1/2 (:254-262), fx()/staffFx() (:264-282).
//
// LOUD STUBS (abort naming the missing dependency, never a silent no-op):
//   * onZap() (the no-argument base seam): Wand.h reduced Java's
//     onZap(Ballistica) to no parameter; the real body is the overload.
//   * wandProc() at the end of onZap: Wand::wandProc is a base loud stub.
//   * fx() (:264-273): MagicMissile/Sample. staffFx(StaffParticle&) (:274-282)
//     IS ported.
//
// PORT DECISIONS (each documented at its site in the .cpp):
//   * corrupt(Mob&) is Java's onZap body from the `instanceof Mob` check up
//     to (not including) wandProc(), factored out so the tests can drive it
//     (the WandOfTransfusion::zapTarget precedent).
//   * A debuff table entry carries the dotted Java class name, its weight, a
//     factory and an applier. Java's HashMap<Class, Float> is a std::vector of
//     entries in declaration order (compat/java_map.h's ordering decision);
//     the factory is Java's Reflection.newInstance. Every buff in the tables is
//     referenced by its factory in this TU, so the table needs no
//     static-archive linkage thunk; the three buffs reached only through
//     Buff::affect/prolong templates (Corruption, Doom, Amok) get one each.
//     Drowsy is not ported: it keeps its name and 0 weight with a null
//     factory, which is enough for the resistance scaling's containsKey check.
//   * AllyBuff.affectAndLoot() is itself a loud refusal in the port. With no
//     hero there is no recipient for its loot/EXP/badge tail, so corruptEnemy
//     performs the real attach head and skips the tail; with a hero it refuses.
//   * GLog, Sample, CellEmitter and CharSprite are unported visuals/audio and
//     are skipped or refused exactly where they carry real state.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
class Mob;
}  // namespace mobs
}  // namespace actors

namespace items {
namespace wands {

// Java: public class WandOfCorruption extends Wand (:79).
class WandOfCorruption : public Wand {
public:
	// One row of Java's static HashMap<Class<? extends Buff>, Float>.
	struct DebuffEntry {
		// The dotted Java class name -- the map key.
		const char* name;
		// The map value: the weighted chance. 0f entries are deliberate.
		float weight;
		// Java: Reflection.newInstance(key). Null only for a name with no
		// ported class (Drowsy); such an entry must keep weight 0.
		spd::Ref<actors::buffs::Buff> (*create)();
		// Java: Buff.append(enemy, key, 6 + buffedLvl()*3). Null exactly
		// when create() is.
		void (*apply)(actors::Char& target, float duration);
	};
	using DebuffTable = std::vector<DebuffEntry>;

	// Java: private static final float MINOR_DEBUFF_WEAKEN = 1/4f; (:89)
	static constexpr float MINOR_DEBUFF_WEAKEN = 1.0f / 4.0f;
	// Java: private static final float MAJOR_DEBUFF_WEAKEN = 1/2f; (:108)
	static constexpr float MAJOR_DEBUFF_WEAKEN = 1.0f / 2.0f;

	WandOfCorruption();
	~WandOfCorruption() override = default;

	// Java's static tables (:90-124), in declaration order.
	static const DebuffTable& minorDebuffs();
	static const DebuffTable& majorDebuffs();

	// Java (:126-193). The base seam dropped the Ballistica parameter
	// (Wand.h), so the override refuses and the overload carries Java's body.
	void onZap() override;
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:238-252). The MagesStaff parameter is reduced away by the seam.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:245), extracted: the proc chance, virtual so the unit test can
	// force the Amok branch.
	virtual float onHitProcChance(int32_t level, actors::Char& attacker);

	// Java (:254-262).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;

	// Java (:264-282).
	void fx() override;
	// Java (:274-282). Black motes falling straight down.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: float corruptingPower = 3 + buffedLvl()/3f; (:142), extracted.
	float corruptingPower();

	// Java (:144-169): the enemy's resistance, after every multiplier.
	float enemyResist(actors::mobs::Mob& enemy);

	// Java (:138-185): the effect half of onZap(), before wandProc().
	void corrupt(actors::mobs::Mob& enemy);

	// Java (:195-220).
	void debuffEnemy(actors::mobs::Mob& enemy, const DebuffTable& category);

	// Java (:222-236).
	void corruptEnemy(actors::mobs::Mob& enemy);
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
