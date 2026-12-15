// SPD-MCU -- port of ...items.weapon.enchantments.Blocking, implementation.
// Blocking.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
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
	"Blocking";
const char* const kBlockBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking$BlockBuff";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// Barrier is referenced by dotted name only (BlockBuff::fx), so its registry
// entry would be dropped with its object file.
spd::Ref<actors::buffs::Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<actors::buffs::Barrier>();
};

}  // namespace

// Java (:43-67).
int Blocking::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	(void)defender;  // only the sprite burst reads it, and that is visual-only

	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 10%, lvl 1 ~ 12%, lvl 2 ~ 14% (:50-53).
	const float procChance =
		(level + 4.0f) / (level + 40.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		const spd::Ref<BlockBuff> b =
			actors::buffs::Buff::affect<BlockBuff>(refOf(attacker),
			                                      kBlockBuff);
		// Java rounds the float product to int.
		const int shield =
			spd::Math::round(powerMulti * (2 + weapon.buffedLvl()));
		b->setShield(shield);

		// Java (:60-62): attacker.sprite.showStatusWithIcon(...) and
		// sprite.emitter().burst(Speck.factory(Speck.LIGHT), 5) are
		// sprite/particle-only; the headless sprite is null.

		// Linker anchor, not a call: see kLinkBarrier.
		(void)kLinkBarrier;
	}

	return damage;
}

// Java (:48).
float Blocking::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Blocking::javaClassName() const {
	return kName;
}

bool Blocking::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Blocking::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// BlockBuff (:71-145).
// ---------------------------------------------------------------------------

Blocking::BlockBuff::BlockBuff() {
	// Java's instance initializer (:73-76).
	type = buffType::POSITIVE;
	shieldUsePriority = 2;
}

// Java (:79-88).
bool Blocking::BlockBuff::act() {
	left -= actors::buffs::HoldFast::buffDecayFactor(*target);
	if (left <= 0.0f) {
		detach();
	} else {
		spend(TICK);
	}
	return true;
}

// Java (:90-94).
void Blocking::BlockBuff::setShield(int shield) {
	ShieldBuff::setShield(shield);
	left = 5.0f;
}

// Java (:96-109). The sprite state is the unported half; with the headless
// null sprite there is nothing to do (Barrier::fx's convention).
void Blocking::BlockBuff::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (!on && target->buff(kBarrier) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Blocking$BlockBuff::fx(false): Barrier and CharSprite are not "
			"ported (Blocking.java:104-106)");
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Blocking$BlockBuff::fx(%s): CharSprite is not ported "
		"(Blocking.java:102-108)",
		on ? "true" : "false");
}

// Java (:111-114).
int32_t Blocking::BlockBuff::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:116-119) -- Image is unported.
void Blocking::BlockBuff::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Blocking$BlockBuff::tintIcon: com.watabou.noosa.Image is not "
		"ported (Java: icon.hardlight(0.5f, 1f, 2f), Blocking.java:118)");
}

// Java (:121-124).
float Blocking::BlockBuff::iconFadePercent() {
	return spd::Math::max(0.0f, (5.0f - left) / 5.0f);
}

// Java (:126-129): Integer.toString((int)left).
spd::String Blocking::BlockBuff::iconTextDisplay() {
	return spd::String(std::to_string(static_cast<int>(left)));
}

// Java (:131-134).
spd::String Blocking::BlockBuff::desc() {
	return messages::Messages::get(messageClass(), "desc", shielding(),
	                               dispTurns(left));
}

// Java (:138-147).
void Blocking::BlockBuff::storeInBundle(spd::Bundle& bundle) const {
	ShieldBuff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
}

void Blocking::BlockBuff::restoreFromBundle(spd::Bundle& bundle) {
	ShieldBuff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
}

const char* Blocking::BlockBuff::javaClassName() const {
	return kBlockBuff;
}

bool Blocking::BlockBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBlockBuff) == 0 ||
	       actors::buffs::ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Blocking::BlockBuff::messageClass() const {
	static const messages::MessageClass kChain{
		kBlockBuff, actors::buffs::ShieldBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking",
	Blocking);
const bool kRegisteredBlockBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking$BlockBuff",
	Blocking::BlockBuff);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
