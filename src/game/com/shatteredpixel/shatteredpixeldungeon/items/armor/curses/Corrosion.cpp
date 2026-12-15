// SPD-MCU -- port of ...items.armor.curses.Corrosion. See Corrosion.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Corrosion.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Corrosion";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";

// Linker anchor, not a call: Ooze is reached through Buff::affect's registry
// lookup (a dotted string), so its translation unit (and its
// SPD_REGISTER_CLASS initialiser) must be kept in the link.
spd::Ref<actors::buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<actors::buffs::Ooze>();
};

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:38-52).
int Corrosion::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/10f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 10.0f) *
	                         support::procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		const int pos = defender.pos;
		// Java: for (int i : PathFinder.NEIGHBOURS9) { ... } (:44-48)
		for (const int32_t offset :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
			// Java: Splash.at(pos+i, 0x000000, 5); -- effects.Splash is
			// unported; a pure particle burst with no game state.

			// Java: if (Actor.findChar(pos+i) != null)
			//           Buff.affect(Actor.findChar(pos+i), Ooze.class)
			//               .set( Ooze.DURATION/2 );
			actors::Char* const ch = actors::Actor::findChar(pos + offset);
			if (ch != nullptr) {
				actors::buffs::Buff::affect<actors::buffs::Ooze>(
					support::refOf(*ch, "Corrosion::proc"), kOoze)
					->set(actors::buffs::Ooze::DURATION / 2.0f);
			}
		}
	}

	// Linker anchor, not a call: see kLinkOoze.
	(void)kLinkOoze;

	return damage;
}

// Java: @Override public boolean curse() (:59-62).
bool Corrosion::curse() {
	return true;
}

const char* Corrosion::javaClassName() const {
	return kName;
}

const messages::MessageClass* Corrosion::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Corrosion::messageClass() const {
	return staticMessageClass();
}

bool Corrosion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Corrosion",
	Corrosion);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
