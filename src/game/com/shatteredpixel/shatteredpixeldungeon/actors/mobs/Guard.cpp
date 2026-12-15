// SPD-MCU -- port of ...actors.mobs.Guard. See Guard.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Guard.h"

#include <cmath>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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

// Cripple is named here only as a string (Buff::prolong takes the dotted
// name), so this TU would otherwise reference no out-of-line Cripple symbol.
// A static library then drops Cripple.cpp.obj and its SPD_REGISTER_CLASS
// initializer never runs, which is exactly the ClassNotFoundException the
// registry lookup throws. This never-called thunk supplies the missing
// reference: constructing a Cripple names Cripple::Cripple(). The volatile
// read in pullEnemy() stops the optimiser from discarding it.
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};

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
//
// PORTED: the PROJECTILE trajectory, the collision/path/pit rejection, the
// nearest-open-cell search and the direct pullEnemy() call.
//
// GUARDED: the `sprite.visible || enemy.sprite.visible` branch (:97-114) needs
// Chains/Pushing/yell/Sample and the sprite parent -- sprite-only, so a
// non-null sprite refuses. The headless port takes Java's else branch
// (pullEnemy directly). pullEnemy's own hero-FOV tail is guarded there.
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
	const mechanics::Ballistica chainPath(
		pos, target, mechanics::Ballistica::PROJECTILE);

	// Java: if (chain.collisionPos != enemy.pos || chain.path.size() < 2
	//           || Dungeon.level.pit[chain.path.get(1)]) return false; (:76-79)
	if (!Dungeon::level) {
		// Java NPEs at Dungeon.level.pit; refuse instead.
		spd::throwJavaException(
			"NullPointerException",
			"Guard::chain(): Dungeon.level is null (Guard.java:78)");
	}
	if (!chainPath.collisionPos.has_value() ||
	    *chainPath.collisionPos != enemy->pos ||
	    chainPath.path.size() < 2 ||
	    Dungeon::level->pit[static_cast<size_t>(chainPath.path.get(1))]) {
		return false;
	}

	// Java (:81-90): find the closest cell to the guard that is open for the
	// target.
	int newPos = -1;
	for (const int32_t i : chainPath.subPath(1, chainPath.dist)) {
		const size_t at = static_cast<size_t>(i);
		if (!Dungeon::level->solid[at] &&
		    actors::Actor::findChar(i) == nullptr &&
		    (Dungeon::level->openSpace[at] ||
		     !Char::hasProp(enemy, Char::Property::LARGE))) {
			newPos = i;
			break;
		}
	}

	if (newPos == -1) {
		return false;  // Java (:91-92)
	}

	// Java: final int newPosFinal = newPos; this.target = newPos; (:94-95)
	this->target = newPos;

	// Java: if (sprite.visible || enemy.sprite.visible) { ... Chains/Pushing
	// ... } else { pullEnemy(enemy, newPos); } (:97-116)
	// Mob::sprite() (Java's method) hides Char's `sprite` field, so the field
	// is read through a base-qualified cast; calling sprite() would refuse.
	if (static_cast<Char&>(*this).sprite != nullptr ||
	    enemy->sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Guard::chain(): the visible chain animation needs Chains, "
			"Pushing, yell, Sample and CharSprite (Guard.java:97-114), which "
			"the headless port does not have");
	}
	pullEnemy(enemy, newPos);

	chainsUsed = true;
	return true;  // Java (:119-120)
}

// Java: private void pullEnemy(Char enemy, int pullPos) (:123-135)
// Live from chain() now. The non-hero path is complete; the hero path is
// guarded after interrupt() because Dungeon.observe()/GameScene.updateFog()
// are unported.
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

	// Linker anchor, not a call: see kLinkCripple. The volatile load is what
	// keeps Cripple.cpp.obj (and its registration) in the link.
	(void)kLinkCripple;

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
