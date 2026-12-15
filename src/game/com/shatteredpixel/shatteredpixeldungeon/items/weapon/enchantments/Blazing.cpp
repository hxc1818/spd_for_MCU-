// SPD-MCU -- port of ...items.weapon.enchantments.Blazing, implementation.
// Blazing.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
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
	"Blazing";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// Burning is reached through the registry by name and through the
// Buff::affect template, neither of which references its constructor symbol.
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};

}  // namespace

// Java (:36-68).
int Blazing::proc(Weapon& weapon, actors::Char& attacker,
                  actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 33%, lvl 1 - 50%, lvl 2 - 60% (:41-44).
	const float procChance =
		(level + 1.0f) / (level + 3.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		float powerMulti = spd::Math::max(1.0f, procChance);

		// Java: if (defender.buff(Burning.class) == null) {
		//           Buff.affect(defender, Burning.class).reignite(defender, 8f);
		//           powerMulti -= 1; } (:45-52)
		if (defender.buff(kBurning) == nullptr) {
			actors::buffs::Buff::affect<actors::buffs::Burning>(
				refOf(defender), kBurning)
				->reignite(defender, 8.0f);
			powerMulti -= 1.0f;
		}

		// Java (:54-62).
		if (powerMulti > 0) {
			int burnDamage = Random::NormalIntRange(
				1, 3 + Dungeon::scalingDepth() / 4);
			burnDamage =
				spd::Math::round(burnDamage * 0.67f * powerMulti);
			if (burnDamage > 0) {
				defender.damage(
					burnDamage, actors::Char::DamageSource(javaClassName()));
			}
		}

		// Java (:66): defender.sprite.emitter().burst(FlameParticle.FACTORY,
		// level + 1); -- sprite/particles are unported, so the burst is
		// dropped (the headless sprite is null and Java's own guard skips it).

		// Linker anchor, not a call: see kLinkBurning.
		(void)kLinkBurning;
	}

	return damage;
}

// Java (:39): procChanceMultiplier(attacker) -> the generic multiplier.
float Blazing::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Blazing::javaClassName() const {
	return kName;
}

bool Blazing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Blazing::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blazing",
	Blazing);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
