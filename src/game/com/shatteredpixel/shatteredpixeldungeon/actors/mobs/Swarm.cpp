// SPD-MCU -- port of ...actors.mobs.Swarm. See Swarm.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Swarm.h"

#include <cmath>
#include <cstddef>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm";

// Java: private static final String GENERATION = "generation"; (:61)
const char* const GENERATION = "generation";

// -fno-rtti: exact dotted names stand in for the buff class tests.
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm", Swarm);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java's instance initializer (:42-55).
Swarm::Swarm() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SwarmSprite";

	HP = HT = 50;
	defenseSkill_ = 5;

	EXP = 3;
	maxLvl = 9;

	flying = true;

	loot =
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
	lootChance_ = 0.1667f;  // by default, see lootChance()
}

const char* Swarm::javaClassName() const {
	return kName;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:63-67)
void Swarm::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(GENERATION, generation);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:69-74)
void Swarm::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	generation = bundle.getInt(GENERATION);
	if (generation > 0) EXP = 0;
}

// Java: @Override public void die(Object cause) (:76-80)
void Swarm::die() {
	flying = false;
	Mob::die();
}

// Java: @Override public int damageRoll() (:82-85)
int32_t Swarm::damageRoll() {
	return Random::NormalIntRange(1, 4);
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:87-120)
int32_t Swarm::defenseProc(Char* enemy, int32_t damage) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Swarm::defenseProc(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;

	// Java: if (HP >= damage + 2) (:90)
	if (HP >= damage + 2) {
		std::vector<int32_t> candidates;

		// Java: int[] neighbours = {pos + 1, pos - 1,
		//     pos + Dungeon.level.width(), pos - Dungeon.level.width()}; (:93)
		// The order is load-bearing: Random.element() indexes this array.
		const int32_t neighbours[4] = {
			pos + 1, pos - 1, pos + level.width(), pos - level.width()};

		for (const int32_t n : neighbours) {
			// Java indexes boolean[] unchecked and throws on a bad cell;
			// BoolArray is a std::vector, so reproduce Java's throw.
			if (n < 0 || n >= level.length()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Swarm::defenseProc(): neighbour %d outside the level", n);
			}
			const std::size_t at = static_cast<std::size_t>(n);
			// Java (:95-100), in Java's short-circuit order.
			if (!level.solid[at] && Actor::findChar(n) == nullptr &&
			    (level.passable[at] || level.avoid[at]) &&
			    (!Char::hasProp(this, Char::Property::LARGE) ||
			     level.openSpace[at])) {
				candidates.push_back(n);
			}
		}

		// Java: if (candidates.size() > 0) (:103)
		if (!candidates.empty()) {
			const spd::Ref<Swarm> clone = split();

			// Java: clone.pos = Random.element(candidates); (:106) -- the only
			// RNG draw of the method, and it happens only in this branch.
			clone->pos = *Random::element(candidates);

			// Java: clone.state = clone.HUNTING; (:107)
			clone->state = clone->HUNTING;

			// Java: GameScene.add(clone, SPLIT_DELAY); (:108). GameScene::add
			// (Mob, float) is not in the M1 GameScene port, so its body is
			// reproduced here (GameScene.java:1176-1185):
			//   Dungeon.level.mobs.add(mob);
			//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
			//   if (scene != null) {
			//       scene.addMobSprite(mob);
			//       Actor.addDelayed(mob, delay);
			//       mob.spendToWhole();
			//   }
			level.mobs.add(clone);
			const float delay =
				static_cast<float>(std::ceil(
					static_cast<double>(Actor::now() + SPLIT_DELAY))) -
				Actor::now();
			if (scenes::GameScene::scene != nullptr) {
				// Java: scene.addMobSprite(clone) -- rendering only (the
				// sprite package is unported); the scheduler half below is
				// what the game logic needs.
				Actor::addDelayed(clone, delay);
				clone->spendToWhole();
			}

			// Java: clone.HP = (HP - damage) / 2; (:110) -- after the level add,
			// as Java's comment explains (ascension reads HP on add).
			clone->HP = (HP - damage) / 2;

			// Java: Actor.add(new Pushing(clone, pos, clone.pos)); (:111)
			// unported: Pushing is a purely visual actor. With the headless
			// null sprite its act() just removes itself and returns true
			// (Pushing.java:67-89), so it has no gameplay effect; scheduling
			// it would need the unported effect class.

			// Java: Dungeon.level.occupyCell(clone); (:113)
			level.occupyCell(*clone);

			// Java: HP -= clone.HP; (:115)
			HP -= clone->HP;
		}
	}

	// Java: return super.defenseProc(enemy, damage); (:119)
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public int attackSkill(Char target) (:122-125)
int32_t Swarm::attackSkill(Char* target) {
	(void)target;
	return 10;
}

// Java: private Swarm split() (:127-143)
spd::Ref<Swarm> Swarm::split() {
	// Java: Swarm clone = new Swarm(); (:128)
	const spd::Ref<Swarm> clone = spd::makeRef<Swarm>();

	// Java: clone.generation = generation + 1; clone.EXP = 0; (:129-130)
	clone->generation = generation + 1;
	clone->EXP = 0;

	// Java: if (buff(Burning.class) != null)
	//           Buff.affect(clone, Burning.class).reignite(clone); (:131-133)
	if (buff(kBurning) != nullptr) {
		unportedMethod("Swarm::split()",
		               "Burning::reignite (Swarm.java:131-133)");
	}

	// Java: if (buff(Poison.class) != null)
	//           Buff.affect(clone, Poison.class).set(3); (:134-136)
	if (buff(kPoison) != nullptr) {
		buffs::Buff::affect<buffs::Poison>(clone, kPoison)->set(3.0f);
	}

	// Java: for (Buff b : buffs()) if (b.revivePersists)
	//           Buff.affect(clone, b.getClass()); (:137-141)
	for (const spd::Ref<buffs::Buff>& b : buffs()) {
		if (b->revivePersists) {
			buffs::Buff::affect<buffs::Buff>(clone, b->javaClassName());
		}
	}

	return clone;
}

// Java: @Override public float lootChance() (:145-149)
float Swarm::lootChance() {
	// Java: lootChance = 1f/(6 * (generation+1)); (:147)
	lootChance_ = 1.0f / static_cast<float>(6 * (generation + 1));

	// Java: return super.lootChance()
	//         * (5f - Dungeon.LimitedDrops.SWARM_HP.count) / 5f; (:148)
	return Mob::lootChance() *
	       (5.0f - static_cast<float>(Dungeon::LimitedDrops::SWARM_HP.count)) /
	       5.0f;
}

// Java: @Override public Item createLoot() (:151-155)
spd::Ref<items::Item> Swarm::createLoot() {
	// Java: Dungeon.LimitedDrops.SWARM_HP.count++; (:153)
	Dungeon::LimitedDrops::SWARM_HP.count++;

	// Java: return super.createLoot(); (:154)
	return Mob::createLoot();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
