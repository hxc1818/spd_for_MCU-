// SPD-MCU -- port of ...actors.mobs.FungalSentry. See FungalSentry.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalSentry.h"

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSentry";

// -fno-rtti: exact dotted names stand in for the class literals.
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSentry",
	FungalSentry);

// Static-archive anchors: both classes are named by dotted strings, so the
// linker could drop their TUs (RotHeart's kLinkToxicGas pattern).
spd::Ref<blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<blobs::ToxicGas>();
};
spd::Ref<buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<buffs::Poison>();
};

}  // namespace

// Java's instance initializer (:34-47).
FungalSentry::FungalSentry() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSentrySprite";

	HP = HT = 200;
	defenseSkill_ = 12;

	EXP = 10;
	maxLvl = -2;

	// Java: state = WANDERING = new Waiting(); -- the assignment chain first
	// replaces the WANDERING state object, then points state at it.
	WANDERING = spd::makeRef<Waiting>(*this);
	state = WANDERING;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::MINIBOSS);

	(void)kLinkToxicGas;
	(void)kLinkPoison;
	immunities.add(spd::String(kToxicGas));
	immunities.add(spd::String(kPoison));
}

const char* FungalSentry::javaClassName() const {
	return kName;
}

// Java: @Override public boolean reset() (:49-52) -- return true.
bool FungalSentry::reset() {
	return true;
}

// Java: @Override public float spawningWeight() (:54-57) -- return 0.
float FungalSentry::spawningWeight() {
	return 0.0f;
}

// Java: @Override protected boolean getCloser(int target) (:59-62) -- false.
bool FungalSentry::getCloser(int target) {
	(void)target;
	return false;
}

// Java: @Override protected boolean getFurther(int target) (:64-67) -- false.
bool FungalSentry::getFurther(int target) {
	(void)target;
	return false;
}

// Java: return Random.NormalIntRange(5, 10); (:71)
int32_t FungalSentry::damageRoll() {
	return Random::NormalIntRange(5, 10);
}

// Java: @Override protected boolean canAttack( Char enemy ) (:74-79)
bool FungalSentry::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"FungalSentry::canAttack(): enemy is null (Java NPEs at "
			"enemy.pos, FungalSentry.java:78)");
	}
	if (Mob::canAttack(enemy)) return true;

	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"FungalSentry::canAttack(): Ballistica.collisionPos is null "
			"(FungalSentry.java:78)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: @Override public int attackProc(Char enemy, int damage) (:83-87)
//   Buff.affect(enemy, Poison.class).extend(6);
//   return super.attackProc(enemy, damage);
int32_t FungalSentry::attackProc(Char* enemy, int32_t damage) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"FungalSentry::attackProc(): enemy is null (Java NPEs in "
			"Buff.affect, FungalSentry.java:85)");
	}
	if (enemy->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"FungalSentry::attackProc(): %s has no shared owner, so "
			"Buff::affect cannot take a Ref<Char> (FungalSentry.java:85)",
			enemy->javaClassName());
	}
	buffs::Buff::affect<buffs::Poison>(enemy->shared_from_this(), kPoison)
		->extend(6);
	return Mob::attackProc(enemy, damage);
}

// Java: @Override public int attackSkill( Char target ) (:89-92) -- return 50.
int32_t FungalSentry::attackSkill(Char* target) {
	(void)target;
	return 50;
}

// Java: private class Waiting extends Mob.Wandering (:99-120)
bool FungalSentry::Waiting::act(bool enemyInFOV, bool justAlerted) {
	// always notices the hero
	if (enemyInFOV) {
		return noticeEnemy();
	}
	// Java: return continueWandering(); -- with getCloser() overridden to
	// false (this mob never moves). Frozen Mob.h declares getCloser()
	// non-virtual, so Mob::Wandering would call the base and move the
	// sentry; the exact consequence of Java's override is inlined here:
	// continueWandering() with getCloser() == false.
	sentry_.enemySeen = false;
	sentry_.target = randomDestination();
	sentry_.spend(Actor::TICK);
	return true;
}

bool FungalSentry::Waiting::noticeEnemy() {
	sentry_.spend(Actor::TICK);
	return Mob::Wandering::noticeEnemy();
}

// Java: Char.throwItems() (Char.java:211-226), called from Char::act()
// because this mob is IMMOVABLE. The representable state is "no heap on the
// cell" (Java does nothing) and it is passed through; a HEAP-typed heap
// refuses at the unported drop. Same seam as RotHeart::throwItems().
void FungalSentry::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"FungalSentry::throwItems(): Dungeon.level is null (Java NPEs "
			"at Dungeon.level.heaps, Char.java:212)");
	}
	const spd::Ref<items::Heap>* const found =
		Dungeon::level->heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"FungalSentry::throwItems() is not implemented yet: it needs "
		"Dungeon.level.drop and Heap.sprite.drop (Char.java:219-224); "
		"Tengu's BombItem/ShockerItem exclusions are unported too");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
