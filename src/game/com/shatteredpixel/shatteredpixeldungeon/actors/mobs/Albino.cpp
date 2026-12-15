// SPD-MCU -- port of ...actors.mobs.Albino. See Albino.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Albino.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino";

// Java: Buff.affect(enemy, Bleeding.class) -- Bleeding's own dotted name.
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino", Albino);

}  // namespace

// Java's instance initializer (:33-41).
Albino::Albino() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.AlbinoSprite";

	HP = HT = 12;
	EXP = 2;

	// unported: items.food.MysteryMeat -- kept as Java's Class form (the
	// dotted name), so createLoot() refuses loudly until the item exists.
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
	lootChance_ = 1.0f;
}

const char* Albino::javaClassName() const {
	return kName;
}

// Java: @Override public int attackProc(Char enemy, int damage) (:43-51)
int32_t Albino::attackProc(Char* enemy, int32_t damage) {
	// super.attackProc: Rat does not override it, so this is Char's.
	damage = Mob::attackProc(enemy, damage);
	// Java's && short-circuits: damage <= 0 consumes no Int(2) draw.
	if (damage > 0 && Random::Int(2) == 0) {
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Albino::attackProc: Buff.affect(null, Bleeding) "
				"(Albino.java:47)");
		}
		if (enemy->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Albino::attackProc: the enemy (%s) has no shared owner; "
				"construct it with spd::makeRef or the class registry",
				enemy->javaClassName());
		}
		// Java evaluates the receiver Buff.affect(...) before the argument
		// Random.NormalFloat(2, 3); the two statements keep that order.
		const spd::Ref<buffs::Bleeding> bleeding =
			buffs::Buff::affect<buffs::Bleeding>(enemy->shared_from_this(),
			                                    kBleeding);
		bleeding->set(Random::NormalFloat(2, 3));
	}

	return damage;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
