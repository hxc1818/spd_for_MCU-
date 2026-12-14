// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Barrier (SPN v4.0.3), implementation. Barrier.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kHoldFast =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
const char* const kBlockBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking$BlockBuff";
const char* const PARTIAL_LOST_SHIELD = "partial_lost_shield";

}  // namespace

// Java's instance initializer (:33-35).
Barrier::Barrier() {
	type = buffType::POSITIVE;
}

// Java (:39-43).
void Barrier::incShield(int amt) {
	ShieldBuff::incShield(amt);
	partialLostShield = 0.0f;
}

// Java (:45-49).
void Barrier::setShield(int shield) {
	ShieldBuff::setShield(shield);
	if (shielding() == shield) {
		partialLostShield = 0.0f;
	}
}

// Java (:51-68).
bool Barrier::act() {
	// Java: HoldFast.buffDecayFactor(target) -- HoldFast is unported; with no
	// instance the factor is exactly 1f.
	if (target != nullptr && target->buff(kHoldFast) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Barrier::act(): HoldFast::buffDecayFactor is not ported "
			"(Barrier.java:54)");
	}
	partialLostShield +=
		spd::Math::min(1.0f, static_cast<float>(shielding()) / 20.0f) * 1.0f;

	if (partialLostShield >= 1.0f) {
		absorbDamage(1);
		partialLostShield = 0.0f;
	}

	if (shielding() <= 0) {
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:70-77) -- CharSprite only.
void Barrier::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (!on && target->buff(kBlockBuff) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Barrier::fx(false): Blocking$BlockBuff and CharSprite are not "
			"ported (Barrier.java:74-75)");
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Barrier::fx(%s): CharSprite is not ported (Barrier.java:72-75)",
		on ? "true" : "false");
}

// Java (:79-82).
int32_t Barrier::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:84-87) -- Image is unported.
void Barrier::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Barrier::tintIcon: com.watabou.noosa.Image is not ported (Java: "
		"icon.hardlight(0.5f, 1f, 2f), Barrier.java:86)");
}

// Java (:89-92).
spd::String Barrier::iconTextDisplay() {
	return spd::String(std::to_string(shielding()));
}

// Java (:94-97).
spd::String Barrier::desc() {
	return messages::Messages::get(messageClass(), "desc", shielding());
}

// Java (:99-111).
void Barrier::storeInBundle(spd::Bundle& bundle) const {
	ShieldBuff::storeInBundle(bundle);
	bundle.putFloat(PARTIAL_LOST_SHIELD, partialLostShield);
}

void Barrier::restoreFromBundle(spd::Bundle& bundle) {
	ShieldBuff::restoreFromBundle(bundle);
	partialLostShield = bundle.getFloat(PARTIAL_LOST_SHIELD);
}

const char* Barrier::javaClassName() const {
	return kName;
}

bool Barrier::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Barrier::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ShieldBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier", Barrier);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
