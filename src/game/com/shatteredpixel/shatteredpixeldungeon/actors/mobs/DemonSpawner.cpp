// SPD-MCU -- port of ...actors.mobs.DemonSpawner. See DemonSpawner.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DemonSpawner.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RipperDemon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner";

// Java: loot = PotionOfHealing.class; (:54) and the AscensionChallenge query
// in act() (:90). Both are named by their dotted Java name.
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";

// Java: public static final String SPAWN_COOLDOWN = "spawn_cooldown";
// SPAWN_RECORDED = "spawn_recorded"; (:159-160)
const char* const SPAWN_COOLDOWN = "spawn_cooldown";
const char* const SPAWN_RECORDED = "spawn_recorded";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner",
	DemonSpawner);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences. Java throws NullPointerException;
// the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
bool flagAt(const watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:43-61).
DemonSpawner::DemonSpawner() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SpawnerSprite";

	HP = HT = 120;
	defenseSkill_ = 0;

	EXP = 15;
	maxLvl = 29;

	state = PASSIVE;

	loot = kPotionOfHealing;
	lootChance_ = 1.0f;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::MINIBOSS);
	properties_.add(Char::Property::DEMONIC);
	properties_.add(Char::Property::STATIC);
}

const char* DemonSpawner::javaClassName() const {
	return kName;
}

// Java: @Override public int drRoll() (:63-66)
//   return super.drRoll() + Random.NormalIntRange(0, 12);
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. Mob does
// not override drRoll(), so super.drRoll() is Char's.
int32_t DemonSpawner::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 12);
}

// Java: @Override public void beckon(int cell) (:68-71) -- //do nothing.
// C++ SHADOW, NOT AN OVERRIDE: frozen Mob.h declares beckon() non-virtual.
void DemonSpawner::beckon(int32_t cell) {
	(void)cell;
}

// Java: @Override public boolean reset() (:73-76) -- return true.
bool DemonSpawner::reset() {
	return true;
}

// Java: @Override protected boolean act() (:83-131)
bool DemonSpawner::act() {
	if (!spawnRecorded) {
		Statistics::spawnersAlive++;
		spawnRecorded = true;
	}

	// Java: if (Dungeon.hero.buff(AscensionChallenge.class) != null
	//           && spawnCooldown > 20) spawnCooldown = 20; (:90-92)
	// With no hero the port has no buff to find -- Java's NPE becomes the
	// "hero has nothing" value (the Mob.h headless policy). A hero that does
	// carry the buff is representable by its dotted name, so the clamp is exact.
	Char* const hero = Dungeon::heroChar();
	if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr &&
	    spawnCooldown > 20.0f) {
		spawnCooldown = 20.0f;
	}

	spawnCooldown -= 1.0f;
	if (spawnCooldown <= 0.0f) {
		// we don't want spawners to store multiple ripper demons
		if (spawnCooldown < -20.0f) {
			spawnCooldown = -20.0f;
		}

		levels::Level& level = levelOrThrow("DemonSpawner::act()");
		std::vector<int32_t> candidates;
		for (const int32_t n : PathFinder::NEIGHBOURS8) {
			const int32_t cell = pos + n;
			if (flagAt(level.passable, cell,
			           "DemonSpawner::act(): passable") &&
			    Actor::findChar(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}

		if (!candidates.empty()) {
			// Java: RipperDemon spawn = new RipperDemon(); (:110)
			const spd::Ref<RipperDemon> spawn = spd::makeRef<RipperDemon>();
			spawn->pos = *Random::element(candidates);
			spawn->state = spawn->HUNTING;

			// Java: GameScene.add(spawn, 1); (:115). GameScene::add(Mob,
			// float) is not in the M1 GameScene port, so its body is
			// reproduced here (GameScene.java:1176-1185):
			//   Dungeon.level.mobs.add(spawn);
			//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
			//   if (scene != null) {
			//       scene.addMobSprite(spawn);
			//       Actor.addDelayed(spawn, delay);
			//       spawn.spendToWhole();
			//   }
			level.mobs.add(spawn);
			const float delay =
				static_cast<float>(std::ceil(static_cast<double>(
					Actor::now() + 1.0f))) -
				Actor::now();
			if (scenes::GameScene::scene != nullptr) {
				// Java: scene.addMobSprite(spawn) -- rendering only (the
				// sprite package is unported); the scheduler half below is
				// what the game logic needs.
				Actor::addDelayed(spawn, delay);
				spawn->spendToWhole();
			}

			// Java: Dungeon.level.occupyCell(spawn); (:116)
			level.occupyCell(*spawn);

			// Java: if (sprite.visible) Actor.add(new Pushing(spawn, pos,
			// spawn.pos)); (:118-120). Sprite-only: `visible` is a
			// CharSprite field the port cannot read, and Pushing only moves
			// the sprite. Headless the branch is skipped; a real sprite
			// refuses rather than guessing `visible`.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod("DemonSpawner::act()",
				               "SpawnerSprite::visible and Pushing "
				               "(DemonSpawner.java:118-120)");
			}

			spawnCooldown += 60.0f;
			if (Dungeon::depth > 21) {
				// 60/53.33/46.67/40 turns to spawn on floor 21/22/23/24
				// Java: spawnCooldown -= Math.min(20, (depth-21)*6.67);
				// A float -= double compound assignment computes in double and
				// narrows on assignment; reproduce that exactly.
				spawnCooldown = static_cast<float>(
					static_cast<double>(spawnCooldown) -
					std::min(20.0, static_cast<double>(Dungeon::depth - 21) *
					                  6.67));
			}
		}
	}
	alerted = false;
	return Mob::act();
}

// Java: @Override public void damage(int dmg, Object src) (:133-142)
//   if (dmg >= 20){
//       //takes 20/21/22/23/24/25/26/27/28/29/30 dmg
//       // at   20/22/25/29/34/40/47/55/64/74/85 incoming dmg
//       dmg = 19 + (int)(Math.sqrt(8*(dmg - 19) + 1) - 1)/2;
//   }
//   spawnCooldown -= dmg;
//   super.damage(dmg, src);
void DemonSpawner::damage(int32_t dmg, const Char::DamageSource& src) {
	if (dmg >= 20) {
		dmg = 19 + static_cast<int32_t>(std::sqrt(static_cast<double>(
		                          8 * (dmg - 19) + 1)) -
		                      1.0) /
		                 2;
	}
	spawnCooldown -= static_cast<float>(dmg);
	Mob::damage(dmg, src);
}

// Java: @Override public Notes.Landmark landmark() (:144-147)
//   return Notes.Landmark.DEMON_SPAWNER;
// Notes is unported; the port returns the dotted enum constant name, the
// Mob::landmark() convention.
const char* DemonSpawner::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".DEMON_SPAWNER";
}

// Java: @Override public void die(Object cause) (:149-157)
//   if (spawnRecorded){
//       Statistics.spawnersAlive--;
//       Notes.remove(landmark());
//   }
//   GLog.h(Messages.get(this, "on_death"));
//   super.die(cause);
void DemonSpawner::die() {
	if (spawnRecorded) {
		Statistics::spawnersAlive--;
		// Java: Notes.remove(landmark()); -- Notes is unported. Removing the
		// journal landmark is bookkeeping, not gameplay state (the counter
		// above is the gameplay record); Dungeon::resetLevel skips
		// Notes.reset() for the same reason.
	}
	// Java: GLog.h(Messages.get(this, "on_death")); -- GLog is unported and
	// this line prints a message only.
	Mob::die();
}

// Java: storeInBundle (:162-167).
void DemonSpawner::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putFloat(SPAWN_COOLDOWN, spawnCooldown);
	bundle.putBool(SPAWN_RECORDED, spawnRecorded);
}

// Java: restoreFromBundle (:169-174).
// Java's JSONObject.get* throws when a key is missing; the port's Bundle
// getters follow org.json's opt-style fallback (compat/Bundle.cpp). Since
// storeInBundle always writes both keys, a save written by the game
// round-trips exactly; only a hand-built bundle differs.
void DemonSpawner::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	spawnCooldown = bundle.getFloat(SPAWN_COOLDOWN);
	spawnRecorded = bundle.getBoolean(SPAWN_RECORDED);
}

// Java: Char.throwItems() (:211-226), called from Char.act() because this mob
// is IMMOVABLE. Java:
//   Heap heap = Dungeon.level.heaps.get(pos);
//   if (heap != null && heap.type == Heap.Type.HEAP
//           && !(heap.peek() instanceof Tengu.BombAbility.BombItem)
//           && !(heap.peek() instanceof Tengu.ShockerAbility.ShockerItem)) {
//       ... Dungeon.level.drop(heap.pickUp(), Random.element(candidates))
//               .sprite.drop(pos);
//   }
// The representable state is "no heap on the cell" (Java does nothing) and it
// is passed through. A HEAP-typed heap would end in Level::drop, a loud stub,
// so it refuses; Tengu's two item exclusions are unported and cannot exist
// here, so the refusal is exact for this build.
void DemonSpawner::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"DemonSpawner::throwItems(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.heaps, Char.java:212)");
	}
	const spd::Ref<items::Heap>* const found =
		Dungeon::level->heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	unportedMethod("DemonSpawner::throwItems()",
	               "Dungeon.level.drop and Heap.sprite.drop "
	               "(Char.java:219-224); Tengu's BombItem/ShockerItem "
	               "exclusions are unported too");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
