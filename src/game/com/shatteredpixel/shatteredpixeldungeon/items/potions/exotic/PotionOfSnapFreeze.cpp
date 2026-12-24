// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfSnapFreeze (SPN v4.0.3), implementation. PotionOfSnapFreeze.h owns
// the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfSnapFreeze.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfSnapFreeze";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

// Roots is reached only through the registry (Buff::prolong) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<actors::buffs::Roots>();
};

// Java dereferences Dungeon.level directly (PotionOfSnapFreeze.java:46).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags,
            int32_t cell, const char* what, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: %s cell %d, length %d", where, what, cell,
			static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(cell)] != 0;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::prolong cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:42-63).
PotionOfSnapFreeze::PotionOfSnapFreeze() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_SNAPFREEZ;
}

void PotionOfSnapFreeze::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfSnapFreeze::shatter");

	if (flagAt(level.heroFOV, cell, "heroFOV",
	           "PotionOfSnapFreeze::shatter")) {
		// Java (:46): identify() is real.
		identify(true);
		// Java (:48): Sample.INSTANCE.play(SHATTER) -- audio only.
	}

	// Java (:51-60).
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int32_t neighbor = cell + offset;
		if (flagAt(level.solid, neighbor, "solid",
		           "PotionOfSnapFreeze::shatter")) {
			continue;
		}

		// Java (:55): Freezing.affect( cell + offset );
		actors::blobs::Freezing::affect(neighbor);

		// Java (:57-59): Char ch = Actor.findChar(cell+offset);
		// if (ch != null) Buff.prolong(ch, Roots.class, Roots.DURATION*2f);
		actors::Char* const ch = actors::Actor::findChar(neighbor);
		if (ch != nullptr) {
			(void)kLinkRoots;
			actors::buffs::Buff::prolong<actors::buffs::Roots>(
				refOf(*ch, "PotionOfSnapFreeze::shatter"), kRoots,
				actors::buffs::Roots::DURATION * 2.0f);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfSnapFreeze::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfSnapFreeze::staticMessageClass() {
	static const messages::MessageClass kPotionOfSnapFreezeClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfSnapFreezeClass;
}

const messages::MessageClass* PotionOfSnapFreeze::messageClass() const {
	return staticMessageClass();
}

bool PotionOfSnapFreeze::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfSnapFreeze = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfSnapFreeze",
	PotionOfSnapFreeze);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
