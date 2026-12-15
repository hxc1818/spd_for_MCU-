// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Crossbow (SPN v4.0.3), implementation. Crossbow.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow";
// Nested class: Java's binary name ('$') is canonical everywhere.
const char* const kChargedShot =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot";

}  // namespace

// Java (:169-181): public static class ChargedShot extends Buff.
class Crossbow::ChargedShot : public actors::buffs::Buff {
public:
	// Java's instance initializer (:171-174): announced + POSITIVE.
	ChargedShot() {
		announced = true;
		type = buffType::POSITIVE;
	}

	// Java (:176-179): BuffIndicator.DUEL_XBOW. BuffIndicator.h is not owned
	// by this wave, so the constant lives here as Java's verbatim id (66)
	// until the UI batch adds it there.
	int32_t icon() override {
		return 66;  // BuffIndicator.DUEL_XBOW (BuffIndicator.java:119)
	}

	const char* javaClassName() const override {
		return kChargedShot;
	}

	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kChargedShot) == 0 ||
		       actors::buffs::Buff::isInstanceOf(javaClassName);
	}

	const messages::MessageClass* messageClass() const override {
		static const messages::MessageClass kChain{
			kChargedShot, actors::buffs::Buff::messageClass()};
		return &kChain;
	}
};

// Java (:39-47). image_ and hitSound are unported asset ids (see the header).
Crossbow::Crossbow() {
	hitSoundPitch = 1.0f;
	tier = 4;
}

// Java (:49-62).
bool Crossbow::doUnequip(actors::hero::Hero* hero, bool collect,
                         bool single) {
	if (KindOfWeapon::doUnequip(hero, collect, single)) {
		// Java: clear ChargedShot when no crossbow remains equipped. That
		// reads hero.buff and hero.belongings, so it is a loud stub.
		unportedMethod("Crossbow::doUnequip(clear charged shot)",
		               "Hero::belongings, Crossbow$ChargedShot and Buff");
		return true;
	}
	return false;
}

// Java (:64-82).
float Crossbow::accuracyFactor(actors::Char* owner, actors::Char* target) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Crossbow::accuracyFactor: owner is null (Java NPE'd at "
			"owner.buff, Crossbow.java:66)");
	}
	if (owner->buff(kChargedShot) != nullptr) {
		// Java schedules a VFX-priority Actor that reports onAbilityKill
		// when a hero's charged shot kills the target, then returns +inf.
		unportedMethod("Crossbow::accuracyFactor(charged shot)",
		               "Actor scheduling, Hero and onAbilityKill");
	}
	return MeleeWeapon::accuracyFactor(owner, target);
}

// Java (:84-107).
int Crossbow::proc(actors::Char* attacker, actors::Char* defender,
                   int damage) {
	const int dmg = MeleeWeapon::proc(attacker, defender, damage);
	// Java's stronger elastic effect: trace a Ballistica past the defender,
	// knock them back with WandOfBlastWave, then detach ChargedShot.
	unportedMethod("Crossbow::proc(elastic)",
	               "Ballistica, WandOfBlastWave and Crossbow$ChargedShot");
	return dmg;
}

// Java (:109-113): 4*(tier+1) base, lvl*tier scaling.
int Crossbow::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * tier;
}

// Java (:115-122): 4 base, up from dart base of 1, +1 per level.
int Crossbow::dartMin() {
	return dartMin(buffedLvl());
}

int Crossbow::dartMin(int32_t lvl) {
	return 4 + lvl;
}

// Java (:124-131): 12 base, up from dart base of 2, +3 per crossbow level.
int Crossbow::dartMax() {
	return dartMax(buffedLvl());
}

int Crossbow::dartMax(int32_t lvl) {
	return 12 + 3 * lvl;
}

// Java (:133-139).
spd::String Crossbow::statsInfo() {
	if (isIdentified()) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                               dartMin(), dartMax());
	}
	return messages::Messages::get(messageClass(), "typical_stats_desc",
	                               dartMin(0), dartMax(0));
}

// Java (:141-153).
void Crossbow::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;
	if (hero != nullptr && hero->buff(kChargedShot) != nullptr) {
		// Java: GLog.w(Messages.get(this, "ability_cant_use"));
		unportedMethod("Crossbow::duelistAbility(cant_use)", "GLog");
	}
	// Java: beforeAbilityUsed, Buff.affect(ChargedShot), sprite.operate,
	// hero.next, afterAbilityUsed.
	unportedMethod("Crossbow::duelistAbility",
	               "beforeAbilityUsed, Buff, Hero sprite/next and "
	               "afterAbilityUsed");
}

// Java (:155-162).
spd::String Crossbow::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               3 + buffedLvl(), 3 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 3,
	                               3);
}

// Java (:164-167).
spd::String Crossbow::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(3 + level));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Crossbow::javaClassName() const {
	return kName;
}

const messages::MessageClass* Crossbow::staticMessageClass() {
	static const messages::MessageClass kCrossbowClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kCrossbowClass;
}

const messages::MessageClass* Crossbow::messageClass() const {
	return staticMessageClass();
}

bool Crossbow::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow",
	Crossbow);
const bool kRegisteredChargedShot = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot",
	Crossbow::ChargedShot);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
