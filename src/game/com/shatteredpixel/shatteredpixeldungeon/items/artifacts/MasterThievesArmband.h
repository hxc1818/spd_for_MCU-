// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// MasterThievesArmband (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/MasterThievesArmband.java (343 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:57-67): levelCap 10, charge 0, partial 0,
//     chargeCap = 5 + level()/2, STEAL default action;
//   * actions() (:71-81);
//   * execute(STEAL) (:83-111): the equip/charge/curse gates, curUser, and
//     usesTargeting (the cell selector itself is UI and unported);
//   * the targeter's decision logic (:113-211) as onSelectTarget() and
//     stealFromMob(): adjacency, the Shopkeeper/Mimic/alignment filters, the
//     surprise bonus, loot-chance multiplier, the StolenTracker bookkeeping,
//     Blindness/Cripple/Weakness prolonging, the artifact proc, the charge/exp
//     spend and the level-up loop;
//   * charge() (:225-241), upgrade() (:243-247), desc() (:249-262);
//   * Thievery::act() (:266-275), gainCharge() (:277-300), steal() (:302-322),
//     stealChance() (:324-328) and chargesToUse() (:330-339);
//   * StolenTracker (:213-218): revivePersists and the two counter helpers.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the armband in the misc slot.
//   * CellSelector/GameScene.selectCell, the sprite attack animation and its
//     Callback are unported: execute() refuses when a GameScene exists, and
//     onSelectTarget() runs stealFromMob() synchronously (headless, no
//     animation) but refuses if the hero has a sprite.
//   * Mob::lootChance() refuses whenever a hero exists, so the post-attack
//     branch after that call aborts in this build; the code itself is Java's.
//   * item.doPickUp() and Dungeon.level.drop().sprite.drop() reach loud stubs /
//     unported sprites; the Item-instance form is written exactly.
//   * Artifact.artifactProc() is not in the ported Artifact base; a file-local
//     exact copy runs the representable branches and refuses the GuidingLight
//     ones (that spell class is unported).
//   * Surprise.hit() is VFX; GLog lines, Sample audio, Catalog.countUse() and
//     the sprite updates are UI/statistics work; each is skipped with a comment.
//   * Hero::earnExp still refuses when a Thievery is attached (Hero.cpp's
//     stub), so gainCharge() is driven directly by tests until that lands.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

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
namespace artifacts {

class MasterThievesArmband : public Artifact {
public:
	// Java (:69): public static final String AC_STEAL = "STEAL";
	static constexpr const char* AC_STEAL = "STEAL";

	MasterThievesArmband();
	~MasterThievesArmband() override = default;

	// Java (:264-340) / (:214-218). Declared first so the members below name
	// the nested types; defined after the class.
	class Thievery;
	class StolenTracker;

	// Java (:71-81).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:83-111).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:113-211): the CellSelector.Listener body. Java's nullable Integer
	// target is std::optional; a null selection returns immediately.
	void onSelectTarget(std::optional<int32_t> target);

	// The callback body after the attack animation (:131-200), for a target
	// already known to be a Mob.
	void stealFromMob(actors::mobs::Mob& ch);

	// Java (:220-223).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:225-241).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:243-247).
	Item& upgrade() override;

	// Java (:249-262).
	spd::String desc() override;

	// Java (:207-210): the selector prompt.
	spd::String prompt();

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:264-340), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`armband_`), set by
// MasterThievesArmband::passiveBuff().
class MasterThievesArmband::Thievery : public Artifact::ArtifactBuff {
public:
	MasterThievesArmband* armband_ = nullptr;

	// Java (:266-275).
	bool act() override;

	// Java (:277-300). Called by Hero::earnExp in Java (Hero.cpp still
	// refuses while this buff is attached).
	void gainCharge(float levelPortion);

	// Java (:302-322).
	bool steal(items::Item& item);

	// Java (:324-328).
	float stealChance(items::Item& item);

	// Java (:330-339).
	int32_t chargesToUse(items::Item& item);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:214-218): a static nested class, so it needs no outer pointer.
class MasterThievesArmband::StolenTracker
	: public actors::buffs::CounterBuff {
public:
	// Java's instance initializer: { revivePersists = true; }.
	StolenTracker();

	// Java (:216): if (stolen) countUp(1);
	void setItemStolen(bool stolen);

	// Java (:217): return count() > 0;
	bool itemWasStolen();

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
