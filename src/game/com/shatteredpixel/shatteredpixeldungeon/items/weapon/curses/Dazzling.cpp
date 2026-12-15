// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Dazzling (SPN v4.0.3), implementation. Dazzling.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Dazzling.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace curses {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Dazzling";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Static-archive link anchor: Blindness is named here only as a registry/text
// string and through the Buff::prolong template, so a static library could
// drop Blindness.cpp.obj and never run its SPD_REGISTER_CLASS initializer.
// This never-invoked thunk supplies the missing reference.
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<actors::buffs::Blindness>();
};

// Java dereferences Dungeon.level directly.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& array, int cell,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d, length %d", where,
			cell, static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

// Java: `ch == Dungeon.hero`.
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first
// (the Guard.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Dazzling::proc: %s has no shared owner, so Buff::prolong cannot "
			"take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:47-66).
int Dazzling::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	(void)weapon;

	// Keep Blindness.cpp.obj (and its registration) in the link.
	(void)kLinkBlindness;

	const float procChance = 1 / 10.0f * procChanceMultiplier(attacker);
	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java: for (Char ch : Actor.chars()) -- chars() returns a copy.
		const spd::HashSet<spd::Ref<actors::Actor>> chars =
			actors::Actor::chars();
		for (const spd::Ref<actors::Actor>& actor : chars) {
			actors::Char* const ch = actor->asChar();
			// Java's chars set only holds Chars.
			if (ch == nullptr) {
				continue;
			}
			// Java: if (ch.fieldOfView != null && ch.fieldOfView[defender.pos])
			if (!ch->fieldOfView.empty() &&
			    boolAt(ch->fieldOfView, defender.pos, "Dazzling::proc")) {
				// Java: Buff.prolong(ch, Blindness.class,
				//     ch == attacker ? Blindness.DURATION
				//                    : Blindness.DURATION/2f);
				const float duration =
					ch == &attacker
						? actors::buffs::Blindness::DURATION
						: actors::buffs::Blindness::DURATION / 2.0f;
				actors::buffs::Buff::prolong<actors::buffs::Blindness>(
					refOf(*ch), kBlindness, duration);

				// Java: if (ch == Dungeon.hero) GameScene.flash(0x80FFFFFF);
				if (isDungeonHero(*ch)) {
					scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));
				}
			}
		}

		// Java: if (Dungeon.level.heroFOV[attacker.pos] ||
		//           Dungeon.level.heroFOV[defender.pos])
		//           Sample.INSTANCE.play(Assets.Sounds.BLAST);
		levels::Level& level = requireLevel("Dazzling::proc");
		if (boolAt(level.heroFOV, attacker.pos, "Dazzling::proc") ||
		    boolAt(level.heroFOV, defender.pos, "Dazzling::proc")) {
			// Audio only: no headless state.
		}
	}

	return damage;
}

// Java (:69-71).
bool Dazzling::curse() {
	return true;
}

const char* Dazzling::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dazzling::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Dazzling",
	Dazzling);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
