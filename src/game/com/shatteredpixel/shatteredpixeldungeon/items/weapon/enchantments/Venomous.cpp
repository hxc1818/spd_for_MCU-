// SPD-MCU -- port of ...items.weapon.enchantments.Venomous, implementation.
// Venomous.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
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
	"Venomous";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// Poison is reached through the registry by name and the Buff::affect
// template, neither of which references its constructor symbol.
spd::Ref<actors::buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<actors::buffs::Poison>();
};

}  // namespace

// Java (:37-61).
int Venomous::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// flat 25% proc chance, effect scales with level (:42-45)
	const float procChance = (1 / 4.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// delays the poison's damage by 3 turns if the enemy had no poison
		// on them already (:49-56)
		spd::Ref<actors::buffs::Buff> poison = defender.buff(kPoison);
		if (poison == nullptr) {
			actors::buffs::Buff::affect<actors::buffs::Poison>(
				refOf(defender), kPoison)
				->delay(3.0f);
			poison = defender.buff(kPoison);
		}
		if (poison != nullptr) {
			static_cast<actors::buffs::Poison*>(poison.get())
				->extend(powerMulti *
				         ((static_cast<float>(level) / 2.0f) + 3.0f));
		}
		// Java: CellEmitter.center(defender.pos).burst(
		//     PoisonParticle.SPLASH, 5); (:60) -- particles are unported.

		// Linker anchor, not a call: see kLinkPoison.
		(void)kLinkPoison;
	}

	return damage;
}

// Java (:42).
float Venomous::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Venomous::javaClassName() const {
	return kName;
}

bool Venomous::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Venomous::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Venomous",
	Venomous);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
