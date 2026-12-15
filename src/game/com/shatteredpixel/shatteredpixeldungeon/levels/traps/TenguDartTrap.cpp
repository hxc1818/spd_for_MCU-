// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// TenguDartTrap (SPN v4.0.3), implementation. TenguDartTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TenguDartTrap.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap";

// Java: `ch instanceof Tengu`. Tengu is not ported; the exact dotted name is
// the -fno-rtti answer, and no Tengu.h is included (see the header note).
const char* const kTengu =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu";

}  // namespace

// Java's instance initializer (:31-34). Runs after PoisonDartTrap's, so it
// flips canBeHidden back to true and turns searching off.
TenguDartTrap::TenguDartTrap() {
	canBeHidden = true;
	canBeSearched = false;
}

// Java: @Override protected int poisonAmount() (:36-43)
int TenguDartTrap::poisonAmount() {
	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		// 51 damage total, equal to poison dart traps on floor 10.
		return 16;
	}
	// 18 damage total.
	return 9;
}

// Java: @Override protected boolean canTarget( Char ch ) (:45-48)
//   return !(ch instanceof Tengu);
bool TenguDartTrap::canTarget(actors::Char& ch) {
	return std::strcmp(ch.javaClassName(), kTengu) != 0;
}

const char* TenguDartTrap::javaClassName() const {
	return kName;
}

bool TenguDartTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       PoisonDartTrap::isInstanceOf(javaClassName);
}

const messages::MessageClass* TenguDartTrap::messageClass() const {
	static const messages::MessageClass kChain{
		kName, PoisonDartTrap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap",
	TenguDartTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
