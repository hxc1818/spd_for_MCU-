// SPD-MCU -- port of ...actors.mobs.Gnoll. See Gnoll.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll";
// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll", Gnoll);
}  // namespace

// Java's instance initializer (:31-42).
Gnoll::Gnoll() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GnollSprite";

	HP = HT = 12;
	defenseSkill_ = 4;

	EXP = 2;
	maxLvl = 8;

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.Gold";
	lootChance_ = 0.5f;
}

const char* Gnoll::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 1, 6 ); (:46)
int32_t Gnoll::damageRoll() {
	return spd::game::com::watabou::utils::Random::NormalIntRange(1, 6);
}

// Java: return 10; (:51)
int32_t Gnoll::attackSkill(Char* target) {
	(void)target;
	return 10;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 2); (:56)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right.
int32_t Gnoll::drRoll() {
	const int32_t base = Char::drRoll();
	return base + spd::game::com::watabou::utils::Random::NormalIntRange(0, 2);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
