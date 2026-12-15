// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Friendly (SPN v4.0.3), implementation. Friendly.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Friendly.h"

#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Friendly";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";

// Static-archive link anchor: Charm is named here only as a registry/text
// string and through the Buff::affect template, so a static library could drop
// Charm.cpp.obj and never run its SPD_REGISTER_CLASS initializer. This
// never-invoked thunk supplies the missing reference.
spd::Ref<actors::buffs::Charm> (*volatile const kLinkCharm)() = []() {
	return spd::makeRef<actors::buffs::Charm>();
};

// Buff::affect takes a Ref<Char>; refuse a Char without a shared owner first
// (the Guard.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Friendly::proc: %s has no shared owner, so Buff::affect cannot "
			"take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:45-65).
int Friendly::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	(void)weapon;

	// Keep Charm.cpp.obj (and its registration) in the link.
	(void)kLinkCharm;

	// Java: if (attacker.buff(Charm.class) != null &&
	//           attacker.buff(Charm.class).object == defender.id())
	//           damage = 0;
	const spd::Ref<actors::buffs::Charm> attackerCharm =
		std::static_pointer_cast<actors::buffs::Charm>(
			attacker.buff(kCharm));
	if (attackerCharm != nullptr && attackerCharm->object == defender.id()) {
		damage = 0;
	}

	const float procChance = 1 / 10.0f * procChanceMultiplier(attacker);
	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java: Buff.affect(attacker, Charm.class,
		//                    Charm.DURATION).object = defender.id();
		actors::buffs::Buff::affect<actors::buffs::Charm>(
			refOf(attacker), kCharm, actors::buffs::Charm::DURATION)
			->object = defender.id();
		// attacker.sprite.centerEmitter()... -- VFX.

		// Java: Charm c = Buff.affect(defender, Charm.class,
		//                            Charm.DURATION/2);
		//       c.ignoreNextHit = true;
		//       c.object = attacker.id();
		const spd::Ref<actors::buffs::Charm> c =
			actors::buffs::Buff::affect<actors::buffs::Charm>(
				refOf(defender), kCharm,
				actors::buffs::Charm::DURATION / 2.0f);
		c->ignoreNextHit = true;
		c->object = attacker.id();
		// defender.sprite.centerEmitter()... -- VFX.
	}

	return damage;
}

// Java (:68-70).
bool Friendly::curse() {
	return true;
}

const char* Friendly::javaClassName() const {
	return kName;
}

const messages::MessageClass* Friendly::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Friendly",
	Friendly);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
