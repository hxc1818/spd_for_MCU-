// SPD-MCU -- port of ...items.weapon.enchantments.Chilling, implementation.
// Chilling.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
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
	"Chilling";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// Chill is reached through the registry by name and through the
// Buff::affect template, neither of which references its constructor symbol.
spd::Ref<actors::buffs::Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<actors::buffs::Chill>();
};

}  // namespace

// Java (:37-58).
int Chilling::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 25%, lvl 1 - 40%, lvl 2 - 50% (:42-45).
	const float procChance =
		(level + 1.0f) / (level + 4.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// adds 3 turns of chill per proc, with a cap of 6 turns (:49-54)
		float durationToAdd = 3.0f * powerMulti;
		const spd::Ref<actors::buffs::Buff> existing =
			defender.buff(kChill);
		if (existing != nullptr) {
			durationToAdd = spd::Math::min(
				durationToAdd,
				(6.0f * powerMulti) - existing->cooldown());
		}

		if (durationToAdd > 0) {
			actors::buffs::Buff::affect<actors::buffs::Chill>(
				refOf(defender), kChill, durationToAdd);
		}
		// Java: Splash.at( defender.sprite.center(), 0xFFB2D6FF, 5 ); (:57)
		// -- sprite/effects are unported, so the spray is dropped (the
		// headless sprite is null).

		// Linker anchor, not a call: see kLinkChill.
		(void)kLinkChill;
	}

	return damage;
}

// Java (:40): procChanceMultiplier(attacker) -> the generic multiplier.
float Chilling::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Chilling::javaClassName() const {
	return kName;
}

bool Chilling::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Chilling::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Chilling",
	Chilling);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
