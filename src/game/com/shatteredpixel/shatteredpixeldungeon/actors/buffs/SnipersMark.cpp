// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SnipersMark (SPN v4.0.3), implementation. SnipersMark.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SnipersMark.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark";
const char* const kSpiritBow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";

// Java's private save keys (:41-42).
const char* const OBJECT = "object";
const char* const BONUS = "bonus";

}  // namespace

// Java's instance initializer (:45-47).
SnipersMark::SnipersMark() {
	type = buffType::POSITIVE;
}

// Java (:49-57).
void SnipersMark::set(int32_t objectId, float bonus) {
	object = objectId;
	percentDmgBonus = bonus;
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SnipersMark::set: Dungeon.hero is null (Java NPE'd at "
			"hero.belongings, SnipersMark.java:53)");
	}
	const spd::Ref<items::Item> bow =
		Dungeon::hero->belongings.getItem(kSpiritBow);
	if (bow != nullptr) {
		// Java: ActionIndicator.setAction(this); -- the action bar is
		// unported UI.
	}
}

// Java (:59-63): super first, then ActionIndicator.clearAction(this).
void SnipersMark::detach() {
	FlavourBuff::detach();
	// Java: ActionIndicator.clearAction(this); -- unported UI.
}

// Java (:65-77).
void SnipersMark::storeInBundle(spd::Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	bundle.putInt(OBJECT, object);
	bundle.putFloat(BONUS, percentDmgBonus);
}

void SnipersMark::restoreFromBundle(spd::Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(OBJECT);
	percentDmgBonus = bundle.getFloat(BONUS);
}

// Java (:79-82): BuffIndicator.MARK (27) is not in the ported constants, and
// ui/BuffIndicator.h is read-only in this wave.
int32_t SnipersMark::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:84-87).
float SnipersMark::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:89-100): the bow's augment picks the action label. A null bow is
// Java's null String; the port returns the EMPTY String (see the header).
spd::String SnipersMark::actionName() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SnipersMark::actionName: Dungeon.hero is null (Java NPE'd at "
			"hero.belongings, SnipersMark.java:90)");
	}
	const spd::Ref<items::Item> bow =
		Dungeon::hero->belongings.getItem(kSpiritBow);
	if (bow == nullptr) {
		return spd::String("");
	}
	const items::weapon::SpiritBow& spiritBow =
		static_cast<const items::weapon::SpiritBow&>(*bow);
	if (spiritBow.augment == items::weapon::Weapon::Augment::SPEED) {
		return messages::Messages::get(messageClass(), "action_name_volley");
	}
	if (spiritBow.augment == items::weapon::Weapon::Augment::DAMAGE) {
		return messages::Messages::get(messageClass(), "action_name_sniper");
	}
	return messages::Messages::get(messageClass(), "action_name_snapshot");
}

// Java (:108-110): the action-bar tint is a plain constant.
int32_t SnipersMark::indicatorColor() {
	return 0x444444;
}

// Java's public `object` field through the Buff.h seam.
int32_t SnipersMark::buffObject() const {
	return object;
}

const char* SnipersMark::javaClassName() const {
	return kName;
}

bool SnipersMark::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SnipersMark::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark",
	SnipersMark);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
