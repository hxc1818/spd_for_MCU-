// SPD-MCU -- port of ...actors.mobs.Crab. See Crab.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"

#include "compat/Bundle.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab";
// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab", Crab);
}  // namespace

// Java's instance initializer (:31-43).
Crab::Crab() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.CrabSprite";

	HP = HT = 15;
	defenseSkill_ = 5;
	baseSpeed = 2.0f;

	EXP = 4;
	maxLvl = 9;

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
	lootChance_ = 0.167f;
}

const char* Crab::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 1, 7 ); (:47)
int32_t Crab::damageRoll() {
	return spd::game::com::watabou::utils::Random::NormalIntRange(1, 7);
}

// Java: return 12; (:52)
int32_t Crab::attackSkill(Char* target) {
	(void)target;
	return 12;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 4); (:57)
// Sequenced explicitly: both calls draw from Random and C++ does not order
// the operands of `+`, while Java evaluates left to right.
int32_t Crab::drRoll() {
	const int32_t base = Char::drRoll();
	return base + spd::game::com::watabou::utils::Random::NormalIntRange(0, 4);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
