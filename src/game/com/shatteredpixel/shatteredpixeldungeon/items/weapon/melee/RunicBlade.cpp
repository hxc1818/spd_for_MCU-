// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.RunicBlade (SPN v4.0.3), implementation. RunicBlade.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade";
// Java's RunicBlade.RunicSlashTracker.class lookup name.
const char* const kRunicSlashTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RunicBlade$RunicSlashTracker";

}  // namespace

// Java (:41-47). image_ and hitSound are unported asset ids (see
// RunicBlade.h).
RunicBlade::RunicBlade() {
	hitSoundPitch = 1.0f;
	tier = 4;
}

// Java (:52-56): essentially a tier 4 weapon with tier 3 base max damage and
// tier 5 scaling -- 20 base, +6 per level.
int RunicBlade::max(int32_t lvl) {
	return 5 * (tier) +
	       spd::Math::round(static_cast<float>(lvl * (tier + 2)));
}

// Java (:58-61). The key resolves to meleeweapon.prompt through the chain.
spd::String RunicBlade::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:63-104).
void RunicBlade::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	unportedMethod("RunicBlade::duelistAbility",
	               "Hero, Actor, Dungeon, GLog, RunicSlashTracker, "
	               "AttackIndicator, Callback, Sample, Invisibility and "
	               "MeleeWeapon::beforeAbilityUsed/afterAbilityUsed/"
	               "onAbilityKill");
}

// Java (:106-113).
spd::String RunicBlade::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               300 + 50 * buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               300);
}

// Java (:115-118).
spd::String RunicBlade::upgradeAbilityStat(int32_t level) {
	return spd::String("+" + std::to_string(300 + 50 * level) + "%");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RunicBlade::javaClassName() const {
	return kName;
}

const messages::MessageClass* RunicBlade::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		&kEquipableClass};
	static const messages::MessageClass kWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		&kKindOfWeaponClass};
	static const messages::MessageClass kMeleeWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"MeleeWeapon",
		&kWeaponClass};
	static const messages::MessageClass kRunicBladeClass{
		kName, &kMeleeWeaponClass};
	return &kRunicBladeClass;
}

const messages::MessageClass* RunicBlade::messageClass() const {
	return staticMessageClass();
}

bool RunicBlade::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RunicBlade$RunicSlashTracker (:121-125).
// ---------------------------------------------------------------------------

class RunicBlade::RunicSlashTracker : public actors::buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public float boost = 2f; (:123) -- no save key in Java.
	float boost = 2.0f;
};

const char* RunicBlade::RunicSlashTracker::javaClassName() const {
	return kRunicSlashTrackerName;
}

bool RunicBlade::RunicSlashTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRunicSlashTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* RunicBlade::RunicSlashTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kRunicSlashTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade",
	RunicBlade);
const bool kRunicSlashTrackerRegistered = SPD_REGISTER_CLASS(
	kRunicSlashTrackerName, RunicBlade::RunicSlashTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
