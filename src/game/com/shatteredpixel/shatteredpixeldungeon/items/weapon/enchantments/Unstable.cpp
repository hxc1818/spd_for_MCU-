// SPD-MCU -- port of ...items.weapon.enchantments.Unstable, implementation.
// Unstable.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Unstable.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Corrupting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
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
	"Unstable";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";

// Java: Reflection.newInstance(Class). Each factory names its class directly,
// which is also what keeps the class's object file linked.
using Factory = spd::Ref<Weapon::Enchantment> (*)();

spd::Ref<Weapon::Enchantment> makeBlazing() {
	return spd::makeRef<Blazing>();
}
spd::Ref<Weapon::Enchantment> makeBlocking() {
	return spd::makeRef<Blocking>();
}
spd::Ref<Weapon::Enchantment> makeBlooming() {
	return spd::makeRef<Blooming>();
}
spd::Ref<Weapon::Enchantment> makeChilling() {
	return spd::makeRef<Chilling>();
}
spd::Ref<Weapon::Enchantment> makeCorrupting() {
	return spd::makeRef<Corrupting>();
}
spd::Ref<Weapon::Enchantment> makeCrystal() {
	return spd::makeRef<Crystal>();
}
spd::Ref<Weapon::Enchantment> makeElastic() {
	return spd::makeRef<Elastic>();
}
spd::Ref<Weapon::Enchantment> makeEldritch() {
	return spd::makeRef<Eldritch>();
}
spd::Ref<Weapon::Enchantment> makeGrim() {
	return spd::makeRef<Grim>();
}
spd::Ref<Weapon::Enchantment> makeKinetic() {
	return spd::makeRef<Kinetic>();
}
spd::Ref<Weapon::Enchantment> makeLucky() {
	return spd::makeRef<Lucky>();
}
spd::Ref<Weapon::Enchantment> makeShocking() {
	return spd::makeRef<Shocking>();
}
spd::Ref<Weapon::Enchantment> makeVampiric() {
	return spd::makeRef<Vampiric>();
}
spd::Ref<Weapon::Enchantment> makeVenomous() {
	return spd::makeRef<Venomous>();
}
spd::Ref<Weapon::Enchantment> makeVorpal() {
	return spd::makeRef<Vorpal>();
}

// Java's randomEnchants declaration order (:32-50): Blazing, Blocking,
// Blooming, Chilling, Corrupting, Crystal, Elastic, Eldritch, Grim, Kinetic,
// Lucky, Shocking, Vampiric, Venomous, Vorpal. Projecting is excluded (no
// on-hit effect) and so is Unstable itself (it cannot proc itself).
const std::vector<Factory>& randomEnchants() {
	static const std::vector<Factory> table = {
		&makeBlazing,  &makeBlocking, &makeBlooming, &makeChilling,
		&makeCorrupting, &makeCrystal, &makeElastic, &makeEldritch,
		&makeGrim,     &makeKinetic,  &makeLucky,    &makeShocking,
		&makeVampiric, &makeVenomous, &makeVorpal,
	};
	return table;
}

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// ConservedDamage is referenced by dotted name only here.
spd::Ref<Kinetic::ConservedDamage> (*volatile const kLinkConservedDamage)() =
	[]() { return spd::makeRef<Kinetic::ConservedDamage>(); };

}  // namespace

// Java (:53-64).
int Unstable::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	int conservedDamage = 0;
	const spd::Ref<actors::buffs::Buff> conserved =
		attacker.buff(kConservedDamage);
	if (conserved != nullptr) {
		conservedDamage =
			std::static_pointer_cast<Kinetic::ConservedDamage>(conserved)
				->damageBonus();
		conserved->detach();
	}

	// Java: Reflection.newInstance(Random.oneOf(randomEnchants))
	//           .proc(weapon, attacker, defender, damage);
	// Random.oneOf(T[]) is one Int(length) draw.
	const std::vector<Factory>& table = randomEnchants();
	const int32_t index =
		Random::Int(static_cast<int32_t>(table.size()));
	damage = table[static_cast<size_t>(index)]()->proc(weapon, attacker,
	                                                  defender, damage);

	// Linker anchor, not a call: see kLinkConservedDamage.
	(void)kLinkConservedDamage;

	return damage + conservedDamage;
}

const char* Unstable::javaClassName() const {
	return kName;
}

bool Unstable::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Unstable::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Unstable",
	Unstable);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
