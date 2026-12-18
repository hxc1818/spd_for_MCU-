// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AscensionChallenge (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/AscensionChallenge.java (412 lines): the post-Amulet ascent
//   difficulty ramp. A resurrect-persisting Buff that stacks per floor
//   ascended and drives the enemy stat/speed boosts, hero speed penalty,
//   beckoning, the 8-stack damage-over-time and the pacifist bookkeeping.
//
// REPRESENTATION: Java's `HashMap<Class<? extends Mob>, Float> modifiers` is a
// class -> factor table queried with `cls.isAssignableFrom(ch.getClass())`.
// -fno-rtti has no isAssignableFrom, so the port keeps a flat table of the
// JVM binary names of every key AND its Java subclasses (transitively, e.g.
// Elemental$NewbornFireElemental), each mapped to its key's factor, and
// matches javaClassName() exactly. No class can match two keys (the keys are
// unrelated Mob subclasses), so HashMap iteration order -- which in Java even
// depends on identity hash codes -- cannot change the result.
//
// PORTED:
//   * the modifier table and statModifier(), the TransmogRat guard (loud
//     refusal, Ratmogrify is unported), the AscensionBuffBlocker bypass;
//   * beckonEnemies(), enemySpeedModifier(), modifyHeroSpeed(),
//     qualifiedForPacifist();
//   * processEnemyKill() (stack decay, Ghoul/RipperDemon half-stacks, the
//     max-level exp grant through Hero::earnExp) and AscensionCorruptResist();
//   * onLevelSwitch() (highest-ascent bookkeeping, boss-level Hunger/Healing
//     refill, HERO_LKD_DR door reset, mob reset/removal, spawnMob);
//   * act() (the 8-stack damage ramp), icon tint, desc() and the save trio
//     ("enemy_stacks"/"damage_inc"/"stacks_lowered");
//   * the nested AscensionBuffBlocker (an empty Buff that exempts a char).
//
// SEAMS (documented at each site in the .cpp):
//   * Ratmogrify.TransmogRat (and getOriginal) is unported: an exact-name
//     match refuses loudly instead of guessing the original char.
//   * Shopkeeper.flee() in onLevelSwitch and DriedRose.GhostHero
//     .sayAppeared() in saySwitch are unported: exact-name matches refuse.
//   * Dungeon::level->spawnMob() is the real Level body now (Wave 54); it is
//     called exactly where Java calls it.
//   * Badges.validateDeathFromFriendlyMagic, GLog and Dungeon.fail(Amulet)
//     in act()'s hero-death tail are unported: that tail refuses loudly after
//     Char::damage() ran.
//   * icon() uses BuffIndicator.AMULET, which ui/BuffIndicator.h does not
//     carry yet (READ-ONLY in this wave); the port returns NONE.
//   * BuffIndicator.refreshHero() and the GLog lines in processEnemyKill/
//     saySwitch are UI and are skipped.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace mobs {
class Mob;
}  // namespace mobs

namespace buffs {

class AscensionChallenge : public Buff {
public:
	// Java's public save keys (:389-392).
	static constexpr const char* STACKS = "enemy_stacks";
	static constexpr const char* DAMAGE = "damage_inc";
	static constexpr const char* STACKS_LOWERED = "stacks_lowered";

	// Java's instance initializer (:242-244): revivePersists = true.
	AscensionChallenge();

	// Java (:105-125): the mob stat multiplier, 1 without the challenge.
	static float statModifier(Char& ch);
	// Java (:128-137).
	static void beckonEnemies();
	// Java (:140-149).
	static float enemySpeedModifier(mobs::Mob& m);
	// Java (:152-159).
	static float modifyHeroSpeed(float speed);
	// Java (:161-166).
	static bool qualifiedForPacifist();
	// Java (:168-212).
	static void processEnemyKill(Char& enemy);
	// Java (:214-240).
	static int32_t ascensionCorruptResist(mobs::Mob& m);

	// Java (:251-287).
	void onLevelSwitch();
	// Java (:292-321).
	void saySwitch();

	// Java (:323-347).
	bool act() override;

	// Java (:349-352) / (:354-367) / (:369-387).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String desc() override;

	// Java (:394-408).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:411): public static class AscensionBuffBlocker extends Buff{}.
	// Chars carrying it are exempt from every ascent modifier.
	class AscensionBuffBlocker;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:246-249).
	float stacks = 0.0f;
	float damageInc = 0.0f;
	bool stacksLowered = false;

	// Java (:290): messages at boss levels only trigger on first ascent.
	bool justAscended = false;
};

// Java (:411).
class AscensionChallenge::AscensionBuffBlocker : public Buff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
