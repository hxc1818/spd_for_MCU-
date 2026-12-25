// SPD-MCU -- port of ...items.weapon.enchantments.Kinetic, implementation.
// Kinetic.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$KineticTracker";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";

}  // namespace

// Java (:39-54).
int Kinetic::proc(Weapon& weapon, actors::Char& attacker,
                  actors::Char& defender, int damage) {
	(void)weapon;
	(void)defender;

	int conservedDamage = 0;
	const spd::Ref<actors::buffs::Buff> conserved =
		attacker.buff(kConservedDamage);
	if (conserved != nullptr) {
		conservedDamage =
			std::static_pointer_cast<ConservedDamage>(conserved)
				->damageBonus();
	}

	// Use a tracker so that we can know the true final damage (:50-52).
	actors::buffs::Buff::affect<KineticTracker>(refOf(attacker), kTracker)
		->conservedDamage = conservedDamage;

	return damage + conservedDamage;
}

const char* Kinetic::javaClassName() const {
	return kName;
}

bool Kinetic::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Kinetic::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// KineticTracker (:56-70).
// ---------------------------------------------------------------------------

Kinetic::KineticTracker::KineticTracker() {
	// Java's instance initializer: { actPriority = Actor.VFX_PRIO; }
	// (:58-60)
	actPriority_ = actors::Actor::VFX_PRIO;
}

// Java (:63-67).
bool Kinetic::KineticTracker::act() {
	detach();
	return true;
}

const char* Kinetic::KineticTracker::javaClassName() const {
	return kTracker;
}

bool Kinetic::KineticTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Kinetic::KineticTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ConservedDamage (:72-145).
// ---------------------------------------------------------------------------

// Java's instance initializer (:74-77).
Kinetic::ConservedDamage::ConservedDamage() {
	type = buffType::POSITIVE;
}

// Java (:79-82).
int32_t Kinetic::ConservedDamage::icon() {
	return ui::BuffIndicator::WEAPON;
}

// Java (:84-94) -- Image is unported.
void Kinetic::ConservedDamage::tintIcon(watabou::noosa::Image& icon) {
	if (preservedDamage >= 10.0f) {
		icon.hardlight(1.0f, 0.0f, 0.0f);
	} else if (preservedDamage >= 5.0f) {
		icon.hardlight(1.0f, 1.0f - (preservedDamage - 5.0f) * 0.2f, 0.0f);
	} else {
		icon.hardlight(1.0f, 1.0f, 1.0f - preservedDamage * 0.2f);
	}
}

// Java (:96-99).
spd::String Kinetic::ConservedDamage::iconTextDisplay() {
	return spd::String(std::to_string(damageBonus()));
}

// Java (:103-105).
void Kinetic::ConservedDamage::setBonus(int bonus) {
	preservedDamage = static_cast<float>(bonus);
}

// Java (:107-109): (int)Math.ceil(preservedDamage).
int Kinetic::ConservedDamage::damageBonus() {
	return static_cast<int>(spd::Math::ceil(preservedDamage));
}

// Java (:111-118).
bool Kinetic::ConservedDamage::act() {
	preservedDamage -= spd::Math::max(preservedDamage * 0.025f, 0.1f);
	if (preservedDamage <= 0.0f) {
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:120-122).
void Kinetic::ConservedDamage::delay(float value) {
	spend(value);
}

// Java (:124-127).
spd::String Kinetic::ConservedDamage::desc() {
	return messages::Messages::get(messageClass(), "desc", damageBonus());
}

// Java (:131-138).
void Kinetic::ConservedDamage::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putFloat(PRESERVED_DAMAGE, preservedDamage);
}

// Java (:140-152 in the reference numbering: the else branch is the old-save
// compatibility path).
void Kinetic::ConservedDamage::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	if (bundle.contains(PRESERVED_DAMAGE)) {
		preservedDamage = bundle.getFloat(PRESERVED_DAMAGE);
	} else {
		preservedDamage = cooldown() / 10.0f;
		spend(cooldown());
	}
}

const char* Kinetic::ConservedDamage::javaClassName() const {
	return kConservedDamage;
}

bool Kinetic::ConservedDamage::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kConservedDamage) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Kinetic::ConservedDamage::messageClass() const {
	static const messages::MessageClass kChain{
		kConservedDamage, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic",
	Kinetic);
const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$KineticTracker",
	Kinetic::KineticTracker);
const bool kRegisteredConserved = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage",
	Kinetic::ConservedDamage);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
