// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Repulsion
// (SPN v4.0.3), implementation. Repulsion.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Repulsion.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Repulsion";

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java (:36-61).
int Repulsion::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, armor.buffedLvl());

	// lvl 0 - 20%, lvl 1 - 33%, lvl 2 - 43%.
	const float procChance =
		static_cast<float>(level + 1) / static_cast<float>(level + 5) *
		procChanceMultiplier(defender);
	levels::Level& lvl = levelOrThrow("Repulsion::proc");
	if (lvl.adjacent(attacker.pos, defender.pos) &&
	    Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		const int oppositeHero =
			attacker.pos + (attacker.pos - defender.pos);
		const mechanics::Ballistica trajectory(
			attacker.pos, oppositeHero, mechanics::Ballistica::MAGIC_BOLT);
		wands::WandOfBlastWave::throwChar(
			attacker, trajectory,
			spd::Math::round(2.0f * powerMulti), true, true, this);
	}

	return damage;
}

const char* Repulsion::javaClassName() const {
	return kName;
}

bool Repulsion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Repulsion::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Repulsion",
	Repulsion);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
