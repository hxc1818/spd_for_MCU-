// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greatshield (SPN v4.0.3), implementation. Greatshield.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatshield.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greatshield";

}  // namespace

// Java (:31-35). image is an unported asset id (see the header).
Greatshield::Greatshield() {
	image_ = sprites::ItemSpriteSheet::GREATSHIELD;
	tier = 5;
}

// Java (:37-41): round(3*(tier+1)) base, lvl*(tier-1) scaling.
int Greatshield::max(int32_t lvl) {
	return spd::Math::round(3.0f * (tier + 1)) + lvl * (tier - 1);
}

// Java (:43-46).
int Greatshield::defenseFactor(actors::Char* owner) {
	(void)owner;
	return DRMax();
}

// Java (:48-50).
int Greatshield::DRMax() {
	return DRMax(buffedLvl());
}

// Java (:52-55).
int Greatshield::DRMax(int32_t lvl) {
	return 6 + 2 * lvl;
}

// Java (:57-63).
spd::String Greatshield::statsInfo() {
	if (isIdentified()) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                               6 + 2 * buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_stats_desc", 6);
}

// Java (:65-68).
void Greatshield::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;
	RoundShield::guardAbility(hero, 3 + buffedLvl(), *this);
}

// Java (:70-77).
spd::String Greatshield::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               3 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 3);
}

// Java (:79-82).
spd::String Greatshield::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(3 + level));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Greatshield::javaClassName() const {
	return kName;
}

const messages::MessageClass* Greatshield::staticMessageClass() {
	static const messages::MessageClass kGreatshieldClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGreatshieldClass;
}

const messages::MessageClass* Greatshield::messageClass() const {
	return staticMessageClass();
}

bool Greatshield::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greatshield",
	Greatshield);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
