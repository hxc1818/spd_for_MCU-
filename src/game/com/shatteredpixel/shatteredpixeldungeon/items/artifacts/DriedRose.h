// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// DriedRose (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/DriedRose.java (1052 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:87-96): levelCap 10, charge/chargeCap 100,
//     SUMMON default action;
//   * actions() (:113-135): the ghost-quest early return, SUMMON's
//     equipped/full/uncursed/MagicImmune/no-ghost gates, DIRECT while a ghost
//     id exists, and OUTFIT's identified/uncursed/not-in-the-vault gate;
//   * defaultAction() (:137-144) (the `ghost` field is always null here, see
//     below, so it is SUMMON);
//   * execute() (:146-218): the SUMMON gates and its spawn-point scan (the
//     GhostHero construction refuses), DIRECT's findGhost refusal and
//     OUTFIT's skipped window;
//   * findGhost()'s two branches (:220-232), both loud refusals;
//   * ghostStrength() (:234-236);
//   * desc() (:238-274) with the level-cap hint, the cursed text, the
//     weapon/armor lines and the strength line;
//   * value() (:276-285) and status() (:287-302) as far as ghostID allows;
//   * passiveBuff() (:304-307), charge() (:309-335) (the no-ghost branch is
//     the only representable one), upgrade() (:337-353);
//   * ghostWeapon()/ghostArmor() (:355-361);
//   * the Bundle pair (:363-395) with Java's exact keys and order:
//     "talkedto", "firstsummon", "ghostID", "petals", then the conditional
//     "weapon"/"armor";
//   * roseRecharge::act() (:397-470): the ghost-id resolution/refusal, the
//     charge curve, the Regeneration gate, the strict `>` rollover, the full
//     reset, and the cursed Wraith spawn branch;
//   * Petal (:490-539): stackable + dropsDownHeap, doPickUp (rose lookup,
//     level-cap discard, upgrade, spends), isUpgradable() = false and
//     isIdentified() = true.
//
// FIELD NAME MAP (no field is renamed; the table records the type changes):
//
//   Java field                         C++ field
//   boolean talkedTo                   bool talkedTo
//   boolean firstSummon                bool firstSummon
//   GhostHero ghost                    NOT PORTED -- see below
//   int ghostID                        int32_t ghostID
//   MeleeWeapon weapon                 spd::Ref<items::weapon::melee::MeleeWeapon> weapon
//   Armor armor                        spd::Ref<items::armor::Armor> armor
//   int droppedPetals                  int32_t droppedPetals
//
// GHOST HERO: Java's GhostHero extends DirectableAlly (itself Ally/NPC/Mob),
// and DirectableAlly is NOT ported -- only NPC and Sheep exist under
// actors/mobs/npcs. Porting GhostHero onto a different base would change its
// type identity and its AI, so it is refused instead: there is no `ghost`
// field, and every place Java dereferences a resolved ghost either stays on
// Java's null branch (charge/upgrade/defaultAction) or refuses loudly
// (findGhost, status, roseRecharge, DIRECT). The nested WndGhostHero window is
// UI and is skipped with a comment.
//
// GHOST QUEST SEAM: Ghost and its Quest are unported. The three Java gates
// (actions/execute/desc) read a pluggable provider, default "not completed"
// (a fresh run's state). When Ghost lands it installs the real query; tests use
// it to reach the completed branches. Same pattern as Dungeon's observe hook.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the rose in the misc slot.
//   * GhostHero/WndGhostHero/WndQuest/WndUseItem/CellSelector and the sprite
//     operate/idle calls are unported; the windows are skipped when no scene
//     exists and refuse when one does.
//   * Stasis.getStasisAlly() is a hero spell with no port, so findGhost()
//     refuses on both branches rather than forgetting a ghost frozen in stasis.
//   * GLog lines, Sample audio, CellEmitter particles, Catalog/Statistics
//     bookkeeping, GameScene.pickUp and the four artifact image ids are
//     UI/audio/statistics/asset work; each is skipped with a comment.
//   * Dungeon.observe() in roseRecharge's cursed branch is the shared loud stub
//     (tests can install its hook).
//   * Petal::doPickUp reaches Hero::spendAndNext only; GameScene.pickUp is
//     skipped. Wraith.spawnAt is real (Wraith is ported).
//   * AlchemyScene does not exist in the port, so desc()'s scene test is the
//     GameScene half only.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace weapon {
class Weapon;
namespace melee {
class MeleeWeapon;
}  // namespace melee
}  // namespace weapon
namespace armor {
class Armor;
}  // namespace armor

namespace artifacts {

class DriedRose : public Artifact {
public:
	// Java (:109-111).
	static constexpr const char* AC_SUMMON = "SUMMON";
	static constexpr const char* AC_DIRECT = "DIRECT";
	static constexpr const char* AC_OUTFIT = "OUTFIT";

	DriedRose();
	~DriedRose() override = default;

	// Java (:397-470), (:490-539). Declared first so the Refs below name the
	// nested types; defined after the class.
	class roseRecharge;
	class Petal;

	// The Ghost.Quest.completed() seam (see the header note). nullptr restores
	// the default, which reports "not completed".
	typedef bool (*GhostQuestCompletedProvider)();
	static void setGhostQuestCompletedProvider(
		GhostQuestCompletedProvider provider);

	// Java (:107): public int droppedPetals = 0;
	int32_t droppedPetals = 0;

	// Java (:113-135).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:137-144).
	spd::String defaultAction() override;

	// Java (:146-218).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:234-236).
	int32_t ghostStrength();

	// Java (:238-274).
	spd::String desc() override;

	// Java (:276-285).
	int value() override;

	// Java (:287-302).
	spd::String status() override;

	// Java (:304-307).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:309-335).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:337-353).
	Item& upgrade() override;

	// Java (:355-361).
	spd::Ref<weapon::Weapon> ghostWeapon();
	spd::Ref<armor::Armor> ghostArmor();

	// Java (:363-395).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:220-232). Private in Java; the nested roseRecharge and status()
	// call it, and C++ nested classes keep that access.
	void findGhost();

	// Java (:98-105).
	bool talkedTo = false;
	bool firstSummon = false;

	// Java (:101-102). `ghost` has no C++ counterpart -- GhostHero is not
	// ported (see the header note).
	int32_t ghostID = 0;

	// Java (:104-105).
	spd::Ref<weapon::melee::MeleeWeapon> weapon;
	spd::Ref<armor::Armor> armor;
};

// Java (:397-470), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`rose_`), set by
// DriedRose::passiveBuff().
class DriedRose::roseRecharge : public Artifact::ArtifactBuff {
public:
	DriedRose* rose_ = nullptr;

	// Java (:399-469).
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:490-539): a static nested item, so it needs no outer pointer.
class DriedRose::Petal : public Item {
public:
	// Java's instance initializer (:492-497).
	Petal();

	// Java (:499-527).
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	// C++ hides the one-argument base overload; Java keeps both.
	using Item::doPickUp;

	// Java (:529-532).
	bool isUpgradable() override;

	// Java (:534-537).
	bool isIdentified() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
