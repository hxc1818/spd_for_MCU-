// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Obfuscation
// (SPN v4.0.3), implementation. Obfuscation.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Obfuscation";

}  // namespace

// Java (:32-36): no proc effect, triggered in Char.stealth().
int Obfuscation::proc(Armor& armor, actors::Char& attacker,
                      actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:38-43).
float Obfuscation::stealthBoost(actors::Char& owner, int level) {
	if (level == -1) {
		return 0.0f;
	}
	return (1.0f + static_cast<float>(level) / 3.0f) *
	       genericProcChanceMultiplier(owner);
}

const char* Obfuscation::javaClassName() const {
	return kName;
}

bool Obfuscation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Obfuscation::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Obfuscation",
	Obfuscation);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
