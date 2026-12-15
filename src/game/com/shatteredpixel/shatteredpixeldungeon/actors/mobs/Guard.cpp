// SPD-MCU -- port of ...actors.mobs.Guard. See Guard.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Guard.h"

#include <cmath>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard";

// Java: private final String CHAINSUSED = "chainsused"; (:160)
const char* const CHAINSUSED = "chainsused";

// -fno-rtti class query: the exact dotted Java name of the buff.
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard", Guard);
}  // namespace

// Test marker definition (see Guard.h).
int Guard::Hunting::actCalls = 0;

// Java's instance initializer (:48-63).
Guard::Guard() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GuardSprite";

	HP = HT = 40;
	defenseSkill_ = 10;

	EXP = 7;
	maxLvl = 14;

	lootCategory = items::Generator::Category::ARMOR;
	lootChance_ = 0.2f;  // by default, see lootChance()

	properties_.add(Char::Property::UNDEAD);

	// Java: HUNTING = new Hunting(); -- replaces Mob's own Hunting instance.
	HUNTING = spd::makeRef<Hunting>(*this);
}

const char* Guard::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange(4, 12); (:67)
int32_t Guard::damageRoll() {
	return Random::NormalIntRange(4, 12);
}

// Java: private boolean chain(int target) (:70-121)
bool Guard::chain(int target) {
	// Java: if (chainsUsed || enemy.properties().contains(
	//           Property.IMMOVABLE)) return false; (:71-72)
	if (chainsUsed) return false;
	if (enemy == nullptr) {
		// Java NPEs at enemy.properties(); refuse instead of dereferencing.
		spd::throwJavaException(
			"NullPointerException",
			"Guard::chain(): enemy is null (Guard.java:71)");
	}
	if (enemy->properties().contains(Char::Property::IMMOVABLE)) return false;

	// Java: Ballistica chain = new Ballistica(pos, target,
	//                                        Ballistica.PROJECTILE); (:74)
	//
	// The trajectory is not ported (only the constants exist, see
	// mechanics/Ballistica.h). Everything after it is documented here so the
	// port can be finished without re-reading the Java:
	//   if (chain.collisionPos != enemy.pos || chain.path.size() < 2
	//           || Dungeon.level.pit[chain.path.get(1)]) return false; (:76-79)
	//   int newPos = -1;
	//   for (int i : chain.subPath(1, chain.dist)) { (:82)
	//       // the closest cell to the guard that is open for the target
	//       if (!Dungeon.level.solid[i] && Actor.findChar(i) == null
	//               && (Dungeon.level.openSpace[i]
	//                   || !Char.hasProp(enemy, Property.LARGE))) {
	//           newPos = i;
	//           break;
	//       }
	//   }
	//   if (newPos == -1) return false; (:91-92)
	//   else {
	//       final int newPosFinal = newPos;
	//       this.target = newPos; (:95)
	//       if (sprite.visible || enemy.sprite.visible) { (:97)
	//           yell(Messages.get(this, "scorpion"));
	//           new Item().throwSound();
	//           Sample.INSTANCE.play(Assets.Sounds.CHAINS);
	//           sprite.parent.add(new Chains(sprite.center(),
	//               enemy.sprite.destinationCenter(), Effects.Type.CHAIN,
	//               new Callback() { public void call() {
	//                   Actor.add(new Pushing(enemy, enemy.pos, newPosFinal,
	//                       new Callback() { public void call() {
	//                           pullEnemy(enemy, newPosFinal);
	//                       }}));
	//                   next();
	//               }}));
	//       } else {
	//           pullEnemy(enemy, newPos); (:115)
	//       }
	//   }
	//   chainsUsed = true;
	//   return true; (:119-120)
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Guard::chain() is not implemented yet: it needs the Ballistica "
		"trajectory (Guard.java:74-120), which is not ported (only the "
		"collision constants exist, mechanics/Ballistica.h; target %d)",
		target);
}

// Java: private void pullEnemy(Char enemy, int pullPos) (:123-135)
// Only reachable from chain(), which refuses at Ballistica until that is
// ported; the body is still kept faithful for when it lands.
void Guard::pullEnemy(Char* enemy, int pullPos) {
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos; refuse instead of dereferencing.
		spd::throwJavaException(
			"NullPointerException",
			"Guard::pullEnemy(): enemy is null (Guard.java:124)");
	}

	// Java: enemy.pos = pullPos; (:124)
	enemy->pos = pullPos;

	// Java: enemy.sprite.place(pullPos); (:125) -- rendering only: the sprite
	// package is unported and headless chars have no sprite, so it is skipped.

	// Java: Dungeon.level.occupyCell(enemy); (:126)
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Guard::pullEnemy(): Dungeon.level is null (Guard.java:126)");
	}
	Dungeon::level->occupyCell(*enemy);

	// Java: Cripple.prolong(enemy, Cripple.class, 4f); (:127)
	// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A char
	// without a shared owner cannot yield one (shared_from_this would hit
	// bad_weak_ptr and terminate), so refuse first.
	if (enemy->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Guard::pullEnemy(): %s has no shared owner, so Cripple.prolong "
			"cannot take a Ref<Char> (Guard.java:127)",
			enemy->javaClassName());
	}
	const spd::Ref<Char> enemyRef = enemy->shared_from_this();
	buffs::Buff::prolong<buffs::Cripple>(enemyRef, kCripple, 4.0f);

	// Java: if (enemy == Dungeon.hero) { (:128)
	//           Dungeon.hero.interrupt();
	//           Dungeon.observe();
	//           GameScene.updateFog();
	//       } else {
	//           enemy.sprite.visible = Dungeon.level.heroFOV[pullPos];
	//       } (:133)
	if (enemy == Dungeon::hero.get()) {
		Dungeon::hero->interrupt();
		// Dungeon.observe() and GameScene.updateFog() are unported: refuse
		// rather than leave the hero's FOV half-updated.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Guard::pullEnemy() is not implemented yet: it needs "
			"Dungeon.observe() and GameScene.updateFog() (Guard.java:130-131), "
			"which are not ported");
	}
	// Java: enemy.sprite.visible = Dungeon.level.heroFOV[pullPos]; (:133) --
	// rendering only, skipped (the sprite package is unported).
}

// Java: @Override public int attackSkill(Char target) (:137-140)
int32_t Guard::attackSkill(Char* target) {
	(void)target;
	return 12;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 7); (:144)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right.
int32_t Guard::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 7);
}

// Java: @Override public float lootChance() (:147-152)
//   // each drop makes future drops 1/3 as likely
//   // so loot chance looks like: 1/5, 1/15, 1/45, 1/135, etc.
//   return super.lootChance()
//       * (float)Math.pow(1/3f, Dungeon.LimitedDrops.GUARD_ARM.count);
// 1/3f is a float, promoted to double for Math.pow; the cast back to float
// happens before the multiply, exactly like Slime/Skeleton.
float Guard::lootChance() {
	const float oneThird = 1.0f / 3.0f;
	const float factor = static_cast<float>(std::pow(
		static_cast<double>(oneThird),
		static_cast<double>(Dungeon::LimitedDrops::GUARD_ARM.count)));
	return Mob::lootChance() * factor;
}

// Java: @Override public Item createLoot() (:154-158)
//   Dungeon.LimitedDrops.GUARD_ARM.count++;
//   return super.createLoot();
spd::Ref<items::Item> Guard::createLoot() {
	Dungeon::LimitedDrops::GUARD_ARM.count++;
	return Mob::createLoot();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:162-166)
void Guard::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putBool(CHAINSUSED, chainsUsed);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:168-172)
// Java's JSONObject.getBoolean throws when the key is missing; the port's
// Bundle::getBoolean follows org.json's opt-style fallback and returns false
// (compat/Bundle.cpp). Since storeInBundle always writes the key, a save
// written by the game round-trips exactly; only a hand-built bundle differs.
void Guard::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	chainsUsed = bundle.getBoolean(CHAINSUSED);
}

// Java: private class Hunting extends Mob.Hunting (:174-191)
bool Guard::Hunting::act(bool enemyInFOV, bool justAlerted) {
	++actCalls;

	// Java: enemySeen = enemyInFOV; (:177)
	guard_.enemySeen = enemyInFOV;

	// Java (:179-188):
	//   if (!chainsUsed && enemyInFOV && !isCharmedBy(enemy)
	//           && !canAttack(enemy)
	//           && Dungeon.level.distance(pos, enemy.pos) < 5
	//           && chain(enemy.pos)) {
	//       return !(sprite.visible || enemy.sprite.visible);
	//   } else {
	//       return super.act(enemyInFOV, justAlerted);
	//   }
	if (!guard_.chainsUsed && enemyInFOV) {
		Char* const enemy = guard_.enemy;
		if (enemy == nullptr) {
			// Java NPEs at isCharmedBy(enemy); refuse instead.
			spd::throwJavaException(
				"NullPointerException",
				"Guard::Hunting::act(): enemy is null (Guard.java:181)");
		}
		if (!guard_.isCharmedBy(*enemy) && !guard_.canAttack(enemy)) {
			if (!Dungeon::level) {
				// Java NPEs at Dungeon.level.distance; refuse instead.
				spd::throwJavaException(
					"NullPointerException",
					"Guard::Hunting::act(): Dungeon.level is null "
					"(Guard.java:183)");
			}
			if (Dungeon::level->distance(guard_.pos, enemy->pos) < 5 &&
			    guard_.chain(enemy->pos)) {
				// Java: return !(sprite.visible || enemy.sprite.visible);
				// The sprite package is unported and headless chars have no
				// sprite, so both .visible reads are Java's "false":
				// !(false || false) == true.
				return true;
			}
		}
	}
	return Mob::Hunting::act(enemyInFOV, justAlerted);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
