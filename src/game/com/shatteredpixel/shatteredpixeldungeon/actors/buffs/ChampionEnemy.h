// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ChampionEnemy (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/ChampionEnemy.java (307 lines): the abstract champion modifier a mob
//   can carry, plus its six concrete variants Blazing, Projecting, AntiMagic,
//   Giant, Blessed and Growing.
//
// PORTED:
//   * the base: POSITIVE + revivePersists, the AllyBuff immunity, icon/tint,
//     the four modifier hooks (meleeDamage, damageTaken, evasion/accuracy,
//     extra reach, on-attack proc), and rollForChampion()'s RNG draw (always
//     one Random.Int(6)) and champion assignment;
//   * every nested champion: its colour/rays, overrides, immunities and save
//     keys (Growing's "multiplier");
//   * Char.properties()' LARGE note for Giant lives in Char.cpp, see below.
//
// SEAMS (documented at each site in the .cpp):
//   * fx(on)'s sprite aura/clearAura -- CharSprite is unported; the headless
//     null sprite skips it, a real sprite refuses loudly.
//   * GameScene::add in Blazing::detach -- the Fire blob itself is seeded
//     (Blob::seed), only its scene sprite is skipped.
//   * Dungeon.scalingDepth(): the frozen Dungeon.cpp stub refuses while a hero
//     exists, so the exact Java body is reproduced locally (depth, or 26 with
//     an AscensionChallenge).
//   * `m instanceof Crab/Thief/Guard/Bat` is the -fno-rtti exact-name check
//     (DwarfKing's convention), with the known subclasses of this tree
//     spelled out.
//   * Char::properties() reads Giant under the DOTTED spelling
//     ("...ChampionEnemy.Giant") in the frozen Char.cpp, so the LARGE property
//     is currently not applied. This class keeps Java's "$" binary name.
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

class ChampionEnemy : public Buff {
public:
	// Java's instance initializer (:44-47) plus the second block adding the
	// AllyBuff immunity (:85-87).
	ChampionEnemy();

	// Java (:49-52).
	int32_t icon() override;
	// Java (:54-57).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:59-64).
	void fx(bool on) override;

	// Java (:66-82): the hooks other systems call on a champion.
	virtual void onAttackProc(Char& enemy);
	virtual bool canAttackWithExtraReach(Char& enemy);
	virtual float meleeDamageFactor();
	virtual float damageTakenFactor();
	virtual float evasionAndAccuracyFactor();

	// Java: public static void rollForChampion(Mob m) (:90-123). Level's
	// rollForChampion(Mob) is a loud stub in the frozen Level.cpp, so this is
	// called directly (by the eventual caller or a test).
	static void rollForChampion(mobs::Mob& m);

	// The nested champions, defined after the base class's closing brace (a
	// nested class cannot derive from its still-incomplete enclosing class).
	class Blazing;
	class Projecting;
	class AntiMagic;
	class Giant;
	class Blessed;
	class Growing;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected int color; protected int rays; (:37-38)
	int32_t color = 0;
	int32_t rays = 0;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
