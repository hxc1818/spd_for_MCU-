// SPD-MCU -- port of ...items.weapon.enchantments.Elastic, implementation.
// Elastic.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"Elastic";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kSpiritBow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// SpiritBow is referenced by dotted name only here, so its registry entry
// would be dropped with its object file. MissileWeapon is abstract (only
// MissileWeapon$PlaceHolder is registered), so it needs no anchor.
spd::Ref<SpiritBow> (*volatile const kLinkSpiritBow)() = []() {
	return spd::makeRef<SpiritBow>();
};

}  // namespace

// Java (:37-58).
int Elastic::proc(Weapon& weapon, actors::Char& attacker,
                  actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 20%, lvl 1 - 33%, lvl 2 - 43% (:42-45).
	const float procChance =
		(level + 1.0f) / (level + 5.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// trace a ballistica to our target (which will also extend past them)
		mechanics::Ballistica trajectory(
			attacker.pos, defender.pos,
			mechanics::Ballistica::STOP_TARGET);
		// trim it to just be the part that goes past them
		trajectory = mechanics::Ballistica(
			trajectory.collisionPos.value(),
			trajectory.path.get(trajectory.path.size() - 1),
			mechanics::Ballistica::PROJECTILE);
		// knock them back along that ballistica
		wands::WandOfBlastWave::throwChar(
			defender, trajectory, spd::Math::round(2 * powerMulti),
			!(weapon.isInstanceOf(kMissileWeapon) ||
			  weapon.isInstanceOf(kSpiritBow)),
			true, this);

		// Linker anchor, not a call: see kLinkSpiritBow.
		(void)kLinkSpiritBow;
	}

	return damage;
}

// Java (:40): procChanceMultiplier(attacker) -> the generic multiplier.
float Elastic::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Elastic::javaClassName() const {
	return kName;
}

bool Elastic::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Elastic::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Elastic",
	Elastic);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
