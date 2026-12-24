// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.CausticBrew (SPN v4.0.3), implementation. CausticBrew.h owns the
// port's scope and the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/CausticBrew.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.CausticBrew";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";

// Ooze is reached only through the registry (Buff::affect) and a template, so
// this never-invoked thunk keeps its translation unit (and registration) in
// the link. The volatile read in shatter() stops the optimiser from dropping
// it (the PotionOfHealing precedent).
spd::Ref<actors::buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<actors::buffs::Ooze>();
};

// Java dereferences Dungeon.level directly (CausticBrew.java:52).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool heroFovAt(levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d, heroFOV length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the PotionOfHealing/FrostBomb convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"CausticBrew::shatter: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

CausticBrew::CausticBrew() {
	image_ = sprites::ItemSpriteSheet::BREW_CAUSTIC;
}

// Java (:48-67).
void CausticBrew::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("CausticBrew::shatter");

	if (heroFovAt(level, cell, "CausticBrew::shatter")) {
		// Java (:53): Sample.INSTANCE.play( Assets.Sounds.SHATTER ) -- audio
		// only, and Sample is unported.
	}

	// Linker anchor, not a call: see kLinkOoze.
	(void)kLinkOoze;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//     Dungeon.level.solid, null ), 3 ); (:56)
	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
		cell, spd::game::com::watabou::utils::BArray::not_(level.solid), 3);

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//           if (PathFinder.distance[i] < Integer.MAX_VALUE) { ... }
	// (:57-66)
	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] < INT32_MAX) {
			// Java: Splash.at( i, 0x000000, 5 ); (:59) -- particle VFX only.
			actors::Char* const ch = actors::Actor::findChar(i);
			if (ch != nullptr) {
				// Java: Buff.affect(ch, Ooze.class).set( Ooze.DURATION );
				const spd::Ref<actors::buffs::Ooze> ooze =
					actors::buffs::Buff::affect<actors::buffs::Ooze>(
						refOf(*ch), kOoze);
				ooze->set(actors::buffs::Ooze::DURATION);
			}
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CausticBrew::javaClassName() const {
	return kName;
}

const messages::MessageClass* CausticBrew::staticMessageClass() {
	static const messages::MessageClass kCausticBrewClass{
		kName, Brew::staticMessageClass()};
	return &kCausticBrewClass;
}

const messages::MessageClass* CausticBrew::messageClass() const {
	return staticMessageClass();
}

bool CausticBrew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Brew::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCausticBrew = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.CausticBrew",
	CausticBrew);

}  // namespace

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
