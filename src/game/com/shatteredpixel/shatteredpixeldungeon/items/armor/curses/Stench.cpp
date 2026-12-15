// SPD-MCU -- port of ...items.armor.curses.Stench. See Stench.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Stench.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Stench";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

// Linker anchor, not a call: ToxicGas is reached through Blob.seed's registry
// lookup (a dotted string), so its translation unit (and its
// SPD_REGISTER_CLASS initialiser) must be kept in the link.
spd::Ref<actors::blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<actors::blobs::ToxicGas>();
};

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:36-47).
int Stench::proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
                 int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/8f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 8.0f) *
	                         support::procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		// Java: GameScene.add( Blob.seed( defender.pos, 250, ToxicGas.class ) );
		const spd::Class* const toxicGas = spd::findClass(kToxicGas);
		if (toxicGas == nullptr) {
			spd::throwJavaException(
				"ClassNotFoundException",
				"Stench::proc: no C++ class is registered under \"%s\"",
				kToxicGas);
		}
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(defender.pos, 250, toxicGas);
		if (!gas) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"Stench::proc: Blob.seed returned null");
		}
		// GameScene.add(gas)'s real half is the scheduler insert; the blob
		// sprite is rendering.
		actors::Actor::add(gas);
	}

	// Linker anchor, not a call: see kLinkToxicGas.
	(void)kLinkToxicGas;

	return damage;
}

// Java: @Override public boolean curse() (:54-57).
bool Stench::curse() {
	return true;
}

const char* Stench::javaClassName() const {
	return kName;
}

const messages::MessageClass* Stench::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Stench::messageClass() const {
	return staticMessageClass();
}

bool Stench::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Stench",
	Stench);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
