// SPD-MCU -- port of ...items.armor.curses.Displacement. See Displacement.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Displacement.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace curses {

using Random = spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Displacement";

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:34-44).
int Displacement::proc(Armor& armor, actors::Char& attacker,
                       actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/20f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 20.0f) *
	                         support::procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		items::scrolls::ScrollOfTeleportation::teleportChar(defender);
		return 0;
	}

	return damage;
}

// Java: @Override public boolean curse() (:51-54).
bool Displacement::curse() {
	return true;
}

const char* Displacement::javaClassName() const {
	return kName;
}

const messages::MessageClass* Displacement::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Displacement::messageClass() const {
	return staticMessageClass();
}

bool Displacement::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	"Displacement",
	Displacement);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
