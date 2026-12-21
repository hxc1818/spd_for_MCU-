// SPD-MCU -- port of ...items.armor.curses.AntiEntropy. See AntiEntropy.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.AntiEntropy";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// Linker anchor, not a call: Burning is reached through Buff::affect's
// registry lookup (a dotted string), so its translation unit (and its
// SPD_REGISTER_CLASS initialiser) must be kept in the link.
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};

// Java dereferences Dungeon.level directly (water): a null level is its NPE.
levels::Level& levelOrThrow(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:41-59).
int AntiEntropy::proc(Armor& armor, actors::Char& attacker,
                      actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/8f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 8.0f) *
	                         support::procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		// Java: for (int i : PathFinder.NEIGHBOURS8)
		//           Freezing.affect(defender.pos+i);
		for (const int32_t offset :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
			actors::blobs::Freezing::affect(defender.pos + offset);
		}

		// Java: if (!Dungeon.level.water[defender.pos])
		//           Buff.affect(defender, Burning.class).reignite(defender, 4);
		if (!levelOrThrow("AntiEntropy::proc")
		         .water[static_cast<size_t>(defender.pos)]) {
			actors::buffs::Buff::affect<actors::buffs::Burning>(
				support::refOf(defender, "AntiEntropy::proc"), kBurning)
				->reignite(defender, 4.0f);
		}

		// Java: defender.sprite.emitter().burst(FlameParticle.FACTORY, 5);
		// sprite is a nullable C++ pointer (Java would NPE); emitter() is null
		// without a live GameScene emitter pool, so the burst is skipped
		// instead of dereferencing it.
		if (defender.sprite != nullptr) {
			if (watabou::noosa::particles::Emitter* const emitter =
			        defender.sprite->emitter()) {
				emitter->burst(effects::particles::FlameParticle::FACTORY, 5);
			}
		}
	}

	// Linker anchor, not a call: see kLinkBurning.
	(void)kLinkBurning;

	return damage;
}

// Java: @Override public boolean curse() (:66-69).
bool AntiEntropy::curse() {
	return true;
}

const char* AntiEntropy::javaClassName() const {
	return kName;
}

const messages::MessageClass* AntiEntropy::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* AntiEntropy::messageClass() const {
	return staticMessageClass();
}

bool AntiEntropy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.AntiEntropy",
	AntiEntropy);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
