// SPD-MCU -- port of ...items.armor.curses.Metabolism. See Metabolism.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:40-65).
int Metabolism::proc(Armor& armor, actors::Char& attacker,
                     actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/6f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 6.0f) *
	                         support::procChanceMultiplier(defender);
	// Java: defender instanceof Hero -- Hero has no subclasses, so the
	// asHero() seam is the exact test.
	if (Random::Float() < procChance && defender.asHero() != nullptr) {
		// Java: int healing = Math.min((int)Hunger.STARVING/100,
		//                              defender.HT - defender.HP);
		// Hunger is not ported in this worktree. Its registry entry is the
		// -fno-rtti answer to "does the C++ class exist"; without it the
		// branch must not silently heal for free.
		if (spd::findClass(kHunger) == nullptr) {
			unportedMethod("Metabolism::proc",
			               "Hunger (not ported in this worktree)");
		}
		// With Hunger registered, its C++ header would still have to exist to
		// call affectHunger()/isStarving(); this port cannot name it yet.
		unportedMethod("Metabolism::proc", "Hunger");
	}

	return damage;
}

// Java: @Override public boolean curse() (:72-75).
bool Metabolism::curse() {
	return true;
}

const char* Metabolism::javaClassName() const {
	return kName;
}

const messages::MessageClass* Metabolism::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Metabolism::messageClass() const {
	return staticMessageClass();
}

bool Metabolism::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism",
	Metabolism);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
