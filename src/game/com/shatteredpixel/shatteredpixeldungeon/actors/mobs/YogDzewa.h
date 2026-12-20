// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   YogDzewa.java (693 lines)
//
// WHAT THIS IS: the fifth and final boss -- the eyeball god Yog-Dzewa. It
// starts dormant (phase 0, invulnerable), wakes when the hero sees it, and
// then fights in five phases: each 300 HP it loses spawns a pair of living
// fists (YogFist, ported in parallel by sw-w26-yog-fist) which make it
// invulnerable again until they die. Between fists it fires death-ray beams
// at the hero and summons minions (Larva, YogRipper, YogEye, YogScorpio).
// At 100 HP the last phase bursts with minions.
//
// PORTED IN FULL (logic identical):
//   * the instance initializers (:69-85, :109-151): stats, HUNTING state,
//     viewDistance, the BOSS/IMMOVABLE/DEMONIC/STATIC properties, the seeded
//     fist-pair selection and the regular/challenge summon rotations;
//   * attackSkill (:156-158) = INFINITE_ACCURACY;
//   * act (:161-357): the FOV refresh, chooseEnemy/enemySeen, the dormant
//     observe/notice block, the death-ray beams (chars, terrain destruction,
//     Invisibility.dispel, damage, boss-score penalty), the ability cooldown
//     and beam targeting, the summon loop (spawn-cell choice closest to the
//     hero, the adjacent-Sheep fallback, GameScene.add bookkeeping,
//     occupyCell) and the final-phase cooldown clamps;
//   * processFistDeath (:359-379): the last fist's death enters phase 5;
//   * isAlive (:381-384) and isInvulnerable (:386-389): phase 0 and any living
//     fist make it invulnerable; it is "alive" through phase 4 even at 0 HP;
//   * damage (:391-440): the per-phase HP floors, the cooldown drain from
//     damage taken, the phase transitions with fist spawning and the
//     LockedFloor time credit;
//   * addFist (:442-472), updateVisibility (:474-489), findFist (:491-498),
//     beckon/clearEnemy/aggro (:500-519), die (:522-550), notice (:552-574),
//     description (:576-585);
//   * storeInBundle/restoreFromBundle (:587-639) with Java's exact keys;
//   * the nested classes: Larva (:641-672), YogRipper (:674-680),
//     YogEye (:681-686) and YogScorpio (:687-692).
//
// SEAMS / LIMITATIONS (unported dependencies, named at each site in the .cpp):
//   * YogFist is delivered at integration by sw-w26-yog-fist. This file never
//     includes its header: the class is referenced by its dotted JVM names
//     ("...YogFist$BurningFist", ...) through the save registry and through
//     the "YogFist" instanceof prefix, exactly like a Blob class name.
//   * YogSprite/LarvaSprite, CellEmitter, Beam.DeathRay,
//     ShadowParticle/PurpleParticle, Music/Sample and BossHealthBar are
//     unported UI/VFX/audio: skipped headless, refused when a sprite exists
//     where the omitted branch is animated. GameScene.targetedCell is wired
//     (a no-op without a scene).
//   * DriedRose.GhostHero and Bestiary are unported and no instance can exist;
//     Badges/GLog are unported message/journal work (the gameplay counters in
//     Statistics are ported).
//   * Pushing is a visual-only actor; skipped with the null sprite.
//
// NAME DEVIATIONS: Java's private phase/abilityCooldown/summonCooldown and the
// summon/target lists are public here because the unit test drives and
// observes them (the Guard::chainsUsed convention).

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Eye.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RipperDemon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Scorpio.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class YogDzewa : public Mob {
public:
	YogDzewa();
	~YogDzewa() override = default;

	const char* javaClassName() const override;

	// Java's nested classes, defined after this class (forward declarations
	// first, exactly like Java's static nested classes).
	class Larva;
	class YogRipper;
	class YogEye;
	class YogScorpio;

	// Java: private static final int MIN_ABILITY_CD = 10; (:90)
	//         MAX_ABILITY_CD = 15; (:91)
	//         MIN_SUMMON_CD = 10; (:94) / MAX_SUMMON_CD = 15; (:95)
	static constexpr int32_t MIN_ABILITY_CD = 10;
	static constexpr int32_t MAX_ABILITY_CD = 15;
	static constexpr int32_t MIN_SUMMON_CD = 10;
	static constexpr int32_t MAX_SUMMON_CD = 15;

	// Java: private int phase = 0; (:87). Public for the test.
	int32_t phase = 0;

	// Java: private float abilityCooldown; (:89) / private float
	// summonCooldown; (:93). Public for the test.
	float abilityCooldown = 0.0f;
	float summonCooldown = 0.0f;

	// Java: ArrayList<Class> fistSummons/challengeSummons/regularSummons
	// (:107-108, :129). The port stores the dotted JVM class names: a Class
	// object is the save registry entry (-fno-rtti), and names survive even
	// when the class (YogFist at this stage) is not registered yet.
	std::vector<std::string> fistSummons;
	std::vector<std::string> challengeSummons;
	std::vector<std::string> regularSummons;

	// Java: ArrayList<Integer> targetedCells (:153).
	std::vector<int32_t> targetedCells;

	// Java: @Override public int attackSkill(Char target) (:156-158)
	int32_t attackSkill(Char* target) override;

	// Java: @Override protected boolean act() (:161-357)
	bool act() override;

	// Java: public void processFistDeath() (:359-379)
	void processFistDeath();

	// Java: @Override public boolean isAlive() (:381-384)
	bool isAlive() const override;

	// Java: @Override public boolean isInvulnerable(Class effect)
	// (:386-389). The Class is the dotted name (-fno-rtti).
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public void damage(int dmg, Object src) (:391-440)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: public void addFist(YogFist fist) (:442-472). YogFist is
	// referenced through the Mob interface; the Ref is the Java object.
	void addFist(const spd::Ref<Mob>& fist);

	// Java: public void updateVisibility(Level level) (:474-489)
	void updateVisibility(levels::Level& level);

	// Java: private YogFist findFist() (:491-498). Public here so the unit
	// test can observe the fist search; the return is Java's YogFist as the
	// ported Mob/Char interface.
	Char* findFist();

	// Java: @Override public void beckon(int cell) (:500-502) -- empty.
	// C++ SHADOW of Mob's non-virtual beckon().
	void beckon(int32_t cell);

	// Java: @Override public void clearEnemy() (:504-507) -- empty.
	// C++ SHADOW of Mob's non-virtual clearEnemy().
	void clearEnemy();

	// Java: @Override public void aggro(Char ch) (:509-519).
	// C++ SHADOW of Mob's non-virtual aggro().
	void aggro(Char* ch);

	// Java: @Override public void die(Object cause) (:522-550). The cause is
	// gone with Char's parameterless die() (Char.h).
	void die() override;

	// Java: @Override public void notice() (:552-574). C++ SHADOW of Mob's
	// non-virtual notice().
	void notice();

	// Java: @Override public String description() (:576-585)
	spd::String description() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:598-615)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:617-639)
	void restoreFromBundle(spd::Bundle& bundle) override;

protected:
	// Java: Char.throwItems() (:211-226), called explicitly by YogDzewa's
	// act(). YogDzewa is IMMOVABLE, so the same representable subset as
	// DemonSpawner's override: no heap on the cell is a no-op; a HEAP-typed
	// heap refuses at Level::drop.
	void throwItems() override;
};

// Java: public static class Larva extends Mob (:641-672).
class YogDzewa::Larva : public Mob {
public:
	Larva();
	~Larva() override = default;

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill(Char target) (:657-660)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int damageRoll() (:662-665)
	int32_t damageRoll() override;

	// Java: @Override public int drRoll() (:667-670)
	int32_t drRoll() override;
};

// Java: public static class YogRipper extends RipperDemon (:674-680).
class YogDzewa::YogRipper : public RipperDemon {
public:
	YogRipper();
	~YogRipper() override = default;

	const char* javaClassName() const override;
};

// Java: public static class YogEye extends Eye (:681-686).
class YogDzewa::YogEye : public Eye {
public:
	YogEye();
	~YogEye() override = default;

	const char* javaClassName() const override;
};

// Java: public static class YogScorpio extends Scorpio (:687-692).
class YogDzewa::YogScorpio : public Scorpio {
public:
	YogScorpio();
	~YogScorpio() override = default;

	const char* javaClassName() const override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
