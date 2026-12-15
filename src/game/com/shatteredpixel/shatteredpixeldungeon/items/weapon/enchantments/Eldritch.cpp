// SPD-MCU -- port of ...items.weapon.enchantments.Eldritch, implementation.
// Eldritch.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Eldritch";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// both buffs are reached through the registry by name and the Buff::affect
// template, neither of which references their constructor symbols.
spd::Ref<actors::buffs::Terror> (*volatile const kLinkTerror)() = []() {
	return spd::makeRef<actors::buffs::Terror>();
};
spd::Ref<actors::buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<actors::buffs::Vertigo>();
};

// Java indexes the boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool fovAt(const actors::Char& ch, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= ch.fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Eldritch::proc: fieldOfView[%d], length %d", cell,
			static_cast<int>(ch.fieldOfView.size()));
	}
	return ch.fieldOfView[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java (:41-63).
int Eldritch::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 25%, lvl 1 - 40%, lvl 2 - 50% (:44-47).
	const float procChance =
		(level + 1.0f) / (level + 4.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// Java: for (Char ch : Actor.chars()) (:49)
		for (const spd::Ref<actors::Actor>& actor :
		     actors::Actor::chars()) {
			actors::Char* const ch = actor->asChar();
			if (ch == nullptr) continue;

			if (ch == &attacker || ch == &defender ||
			    ch->alignment == attacker.alignment) {
				continue;
			}
			// Java: ch.fieldOfView != null && (ch.fieldOfView[attacker.pos]
			//       || ch.fieldOfView[defender.pos]) (:54)
			if (!ch->fieldOfView.empty() &&
			    (fovAt(*ch, attacker.pos) || fovAt(*ch, defender.pos))) {
				if (ch == Dungeon::heroChar()) {
					actors::buffs::Buff::affect<actors::buffs::Vertigo>(
						refOf(defender), kVertigo, 5.0f);
				} else {
					actors::buffs::Buff::affect<actors::buffs::Terror>(
						refOf(*ch), kTerror, powerMulti * 5.0f)
						->object = attacker.id();
				}
			}
		}

		// Java: new Flare( 5, 24 ).color( 0xFF0000, true )
		//                  .show( attacker.sprite, 1f ); (:65)
		// -- effects are unported, so the flare is dropped.

		// Linker anchors, not calls: see kLinkTerror/kLinkVertigo.
		(void)kLinkTerror;
		(void)kLinkVertigo;
	}

	return damage;
}

// Java (:44): procChanceMultiplier(attacker) -> the generic multiplier.
float Eldritch::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Eldritch::javaClassName() const {
	return kName;
}

bool Eldritch::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Eldritch::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Eldritch",
	Eldritch);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
