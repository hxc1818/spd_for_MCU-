// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Entanglement
// (SPN v4.0.3), implementation. Entanglement.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Entanglement.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Entanglement";

}  // namespace

// Java (:42-61).
int Entanglement::proc(Armor& armor, actors::Char& attacker,
                       actors::Char& defender, int damage) {
	(void)attacker;
	const int level = spd::Math::max(0, armor.buffedLvl());
	const float procChance = 1 / 4.0f * procChanceMultiplier(defender);

	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// Java: Buff.affect(defender, Earthroot.Armor.class).level(
		//     Math.round((5 + 2*level)*powerMulti));
		// Earthroot$Armor is not ported: the registry holds an
		// unportedClass() stub for it, so constructing it would abort with
		// its Java name anyway. Refuse here, at the Java call site.
		const int shieldLevel = spd::Math::round(
			static_cast<float>(5 + 2 * level) * powerMulti);
		(void)shieldLevel;
		unportedMethod(
			"Entanglement::proc",
			"Earthroot$Armor (unported); CellEmitter and PixelScene are "
			"visual-only");
	}

	return damage;
}

const char* Entanglement::javaClassName() const {
	return kName;
}

bool Entanglement::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Entanglement::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Entanglement",
	Entanglement);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
