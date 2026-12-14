// SPD-MCU -- port of ...actors.mobs.Rat. See Rat.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat";

// Java: private static final String RAT_ALLY = "rat_ally"; (:69)
const char* const RAT_ALLY = "rat_ally";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat", Rat);
}  // namespace

// Java's instance initializer (:33-40).
Rat::Rat() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.RatSprite";

	HP = HT = 8;
	defenseSkill_ = 2;

	maxLvl = 5;
}

const char* Rat::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:42-52)
//     if (alignment != Alignment.ALLY
//             && Dungeon.level.heroFOV[pos]
//             && Dungeon.hero.armorAbility instanceof Ratmogrify) {
//         alignment = Alignment.NEUTRAL;
//         if (enemy == Dungeon.hero) enemy = null;
//         if (state == SLEEPING) state = WANDERING;
//     }
//     return super.act();
// Ratmogrify and every concrete ArmorAbility are unported in this build
// (ArmorAbility.h holds only the abstract base), so the instanceof test is
// always false and the body (:47-49) is unreachable. No state is mutated.
bool Rat::act() {
	return Mob::act();
}

// Java: return Random.NormalIntRange( 1, 4 ); (:56)
int32_t Rat::damageRoll() {
	return spd::game::com::watabou::utils::Random::NormalIntRange(1, 4);
}

// Java: return 8; (:61)
int32_t Rat::attackSkill(Char* target) {
	(void)target;
	return 8;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 1); (:66)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right.
int32_t Rat::drRoll() {
	const int32_t base = Char::drRoll();
	return base + spd::game::com::watabou::utils::Random::NormalIntRange(0, 1);
}

// Java: @Override public void storeInBundle(Bundle bundle) (:71-75)
void Rat::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	if (alignment == Alignment::ALLY) bundle.putBool(RAT_ALLY, true);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:77-81)
void Rat::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	if (bundle.contains(RAT_ALLY)) alignment = Alignment::ALLY;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
