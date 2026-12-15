// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential
// (SPN v4.0.3), implementation. Potential.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential";

}  // namespace

// Java (:42-57).
int Potential::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)attacker;
	const int level = spd::Math::max(0, armor.buffedLvl());

	// lvl 0 - 16.7%, lvl 1 - 28.6%, lvl 2 - 37.5%.
	const float procChance =
		static_cast<float>(level + 1) / static_cast<float>(level + 6) *
		procChanceMultiplier(defender);
	if (Random::Float() < procChance && defender.asHero() != nullptr) {
		const float powerMulti = spd::Math::max(1.0f, procChance);
		(void)powerMulti;
		// Java: int wands = ((Hero)defender).belongings.charge(powerMulti);
		//       if (wands > 0) defender.sprite.centerEmitter().burst(...);
		// Belongings::charge is not ported, and the particle burst is
		// visual-only. Refuse instead of pretending no wand was charged.
		unportedMethod("Potential::proc",
		               "Hero::belongings.charge and EnergyParticle");
	}

	return damage;
}

const char* Potential::javaClassName() const {
	return kName;
}

bool Potential::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Potential::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential",
	Potential);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
