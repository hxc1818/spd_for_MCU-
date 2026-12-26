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
//   * defaultAction() (:137-144): DIRECT while the ghost resolves, else
//     SUMMON;
//   * execute() (:146-218): the SUMMON gates, its spawn-point scan and the
//     GhostHero summon (add, occupy, spend/busy, first-summon yell, say lines,
//     dispel, artifact-used hook, charge reset), DIRECT's findGhost + cell
//     selector, OUTFIT's skipped window;
//   * findGhost() (:220-232): the actor lookup (Java's ClassCastException kept
//     for the non-ghost case), the Stasis ally fallback and the ID reset;
//   * ghostStrength() (:234-236);
//   * desc() (:238-274) with the level-cap hint, the cursed text, the
//     weapon/armor lines and the strength line;
//   * value() (:276-285) and status() (:287-302), including the ghost's HP
//     percentage (Java's divide-by-zero stays a loud ArithmeticException);
//   * passiveBuff() (:304-307), charge() (:309-335) (both the charge and the
//     ghost-healing branches), upgrade() (:337-353);
//   * ghostWeapon()/ghostArmor() (:355-361);
//   * the Bundle pair (:363-395) with Java's exact keys and order:
//     "talkedto", "firstsummon", "ghostID", "petals", then the conditional
//     "weapon"/"armor";
//   * roseRecharge::act() (:397-470): the ghost resolution and healing, the
//     charge curve, the Regeneration gate, the strict `>` rollover, the full
//     reset, and the cursed Wraith spawn branch;
//   * Petal (:490-539): stackable + dropsDownHeap, doPickUp (rose lookup,
//     level-cap discard, upgrade, spends), isUpgradable() = false and
//     isIdentified() = true.
//
// FIELD NAME MAP (the table records the type changes; `ghost_` keeps Java's
// field name with the port's trailing underscore):
//
//   Java field                         C++ field
//   boolean talkedTo                   bool talkedTo
//   boolean firstSummon                bool firstSummon
//   GhostHero ghost                    std::weak_ptr<GhostHero> ghost_
//   int ghostID                        int32_t ghostID
//   MeleeWeapon weapon                 spd::Ref<items::weapon::melee::MeleeWeapon> weapon
//   Armor armor                        spd::Ref<items::armor::Armor> armor
//   int droppedPetals                  int32_t droppedPetals
//
// GHOST HERO: Java's GhostHero extends DirectableAlly (itself NPC/Mob).
// DirectableAlly has no ported class of its own, so GhostHero below folds its
// fields and its two AI states (Wandering/Hunting) in and extends the ported
// NPC -- the closest available base. GhostHero itself is complete: the rose
// reference, stat updates, equipment hooks, combat overrides, ally direction,
// save keys and the say* lines. Java's DriedRose <-> GhostHero references form
// a cycle, so the outer artifact holds `ghost` as a std::weak_ptr: every reader
// locks it, and the level's mob list owns the GhostHero exactly as Java's actor
// list does. findGhost(), execute(SUMMON/DIRECT), status(), charge(), upgrade(),
// defaultAction() and roseRecharge use it. The nested WndGhostHero window is UI
// and is skipped with a comment.
//
// GHOST QUEST SEAM: Ghost and its Quest are unported. The three Java gates
// (actions/execute/desc) read a pluggable provider, default "not completed"
// (a fresh run's state). When Ghost lands it installs the real query; tests use
// it to reach the completed branches. Same pattern as Dungeon's observe hook.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which checks the artifact, misc and
//     ring slots; tests place the rose in the misc slot.
//   * WndGhostHero (the OUTFIT window) is unported; OUTFIT is skipped when no
//     scene exists and refuses when one does.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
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

	// Java (:397-470), (:490-539), (:541-872), (:874-1051). Declared first so
	// the Refs below name the nested types; defined after the class.
	class roseRecharge;
	class Petal;
	class GhostHero;
	class WndGhostHero;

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
	// call it, and C++ nested classes keep that access. Returns Java's
	// resolved `ghost` field (stored weakly here), null when there is none.
	spd::Ref<GhostHero> findGhost();

	// Java (:98-105).
	bool talkedTo = false;
	bool firstSummon = false;

	// Java (:101-102). `ghost` is a weak reference: Java's DriedRose <->
	// GhostHero references form a cycle, which a shared_ptr field would leak.
	// The level's mob list owns the GhostHero, like Java's actor list.
	std::weak_ptr<GhostHero> ghost_;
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

// Java (:541-872): public static class GhostHero extends DirectableAlly.
// DirectableAlly is not a ported class (see the header note), so its fields
// and its Wandering/Hunting states are folded in here. The class extends NPC,
// which supplies the Mob AI, the scheduler identity and the interaction seam.
class DriedRose::GhostHero : public actors::mobs::npcs::NPC {
public:
	// Java's instance initializer (:543-552) plus DirectableAlly's.
	GhostHero();
	explicit GhostHero(DriedRose& rose);

	// Java (:554): private DriedRose rose = null. A Ref, not a raw pointer:
	// Java's reference keeps the artifact alive, and the port's ownership is
	// shared like every actor's.
	spd::Ref<DriedRose> rose_;

	// DirectableAlly's direction state (DirectableAlly.java).
	bool attacksAutomatically = true;
	int32_t defendingPos = -1;
	bool movingToDefendPos = false;

	// DirectableAlly's inner AI states, re-based on Mob's.
	class Wandering;
	class Hunting;

	// DirectableAlly's direction API.
	void defendPos(int32_t cell);
	void clearDefensingPos();
	void followHero();
	void targetChar(actors::Char* ch);
	// Java overrides the (non-virtual in C++) Mob::aggro: this SHADOW is used
	// by GhostHero's own code; Mob-internal calls still bind Mob::aggro.
	void aggro(actors::Char* ch);
	void directTocell(int32_t cell);

	// Java (:585-598).
	void updateRose();

	// Java (:600-608).
	spd::Ref<weapon::Weapon> weapon();
	spd::Ref<armor::Armor> armor();

	// Java (:610-623).
	bool act() override;

	// Java (:625): public static class NoRoseDamage{} -- the damage source.
	class NoRoseDamage {};

	// Java (:627-748).
	int32_t attackSkill(actors::Char* target) override;
	float attackDelay() override;
	bool canAttack(actors::Char* enemy) override;
	int32_t damageRoll() override;
	int32_t attackProc(actors::Char* enemy, int32_t damage) override;
	int32_t defenseProc(actors::Char* enemy, int32_t damage) override;
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	float speed() override;
	int32_t defenseSkill(actors::Char* enemy) override;
	int32_t drRoll() override;
	int32_t glyphLevel(const char* glyphClassName) override;

	// Java (:750-765).
	bool interact(actors::Char* c) override;

	// Java (:767-784).
	void die() override;
	void destroy() override;

	// DirectableAlly's save keys ("defend_pos", "moving_to_defend").
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:786-862): the dialogue lines. GLog and audio are unported, so
	// the bodies pick nothing (documented in the .cpp).
	void sayAppeared();
	void sayBoss();
	void sayDefeated();
	void sayHeroKilled();
	void sayAnhk();

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const;
	// Char has no isInstanceOf virtual (only Item/Buff do), so this is a
	// GhostHero query, not an override.
	bool isInstanceOf(const char* javaClassName) const;

private:
	void init();
};

// Java: DirectableAlly$Wandering -- always moves toward the hero/defend cell.
class DriedRose::GhostHero::Wandering
	: public actors::mobs::Mob::Wandering {
public:
	explicit Wandering(GhostHero& ghost)
		: actors::mobs::Mob::Wandering(ghost), ghost_(ghost) {}

	bool act(bool enemyInFOV, bool justAlerted) override;

private:
	GhostHero& ghost_;
};

// Java: DirectableAlly$Hunting -- gives up the chase when the defend cell is
// in the hero's FOV and the enemy cannot be attacked.
class DriedRose::GhostHero::Hunting
	: public actors::mobs::Mob::Hunting {
public:
	explicit Hunting(GhostHero& ghost)
		: actors::mobs::Mob::Hunting(ghost), ghost_(ghost) {}

	bool act(bool enemyInFOV, bool justAlerted) override;

private:
	GhostHero& ghost_;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
