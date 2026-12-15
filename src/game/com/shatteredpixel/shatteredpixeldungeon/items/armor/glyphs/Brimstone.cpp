// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone
// (SPN v4.0.3), implementation. Brimstone.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"

#include <cstring>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone";

}  // namespace

// Java (:32-36): no proc effect, triggers in Char.isImmune (Burning) and in
// Burning.reignite (the per-turn barrier).
int Brimstone::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

const char* Brimstone::javaClassName() const {
	return kName;
}

bool Brimstone::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Brimstone::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone",
	Brimstone);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
