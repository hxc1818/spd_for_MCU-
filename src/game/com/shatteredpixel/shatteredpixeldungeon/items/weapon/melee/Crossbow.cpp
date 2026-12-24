// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Crossbow (SPN v4.0.3), implementation. Crossbow.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"

#include <cstring>
#include <limits>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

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
// Java's anonymous Actor in accuracyFactor().
const char* const kKillCreditActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow$1";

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
	image_ = sprites::ItemSpriteSheet::CROSSBOW;
	hitSoundPitch = 1.0f;
	tier = 4;
}

// Java (:49-62).
bool Crossbow::doUnequip(actors::hero::Hero* hero, bool collect,
                         bool single) {
	if (KindOfWeapon::doUnequip(hero, collect, single)) {
		if (hero != nullptr && hero->buff(kChargedShot) != nullptr &&
		    !(hero->belongings.weapon() != nullptr &&
		      hero->belongings.weapon()->isInstanceOf(kName)) &&
		    !(hero->belongings.secondWep() != nullptr &&
		      hero->belongings.secondWep()->isInstanceOf(kName))) {
			// clear charged shot if no crossbow is equipped
			hero->buff(kChargedShot)->detach();
		}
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
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Crossbow::accuracyFactor: target is null (Java NPE'd at "
			"target.isAlive, Crossbow.java:72)");
	}
	if (owner->buff(kChargedShot) != nullptr) {
		// Java's anonymous VFX-priority Actor (:67-77): on the next frame it
		// credits an ability kill if a hero's charged shot killed the target.
		class KillCreditActor : public actors::Actor {
		public:
			KillCreditActor(const spd::Ref<actors::Char>& owner,
			                const spd::Ref<actors::Char>& target)
				: owner_(owner), target_(target) {
				actPriority_ = VFX_PRIO;
			}

			const char* javaClassName() const override {
				return kKillCreditActorName;
			}

			spd::Ref<actors::Actor> self_;

		protected:
			bool act() override {
				actors::hero::Hero* const hero = owner_->asHero();
				if (hero != nullptr && !target_->isAlive()) {
					MeleeWeapon::onAbilityKill(hero, target_.get());
				}
				actors::Actor::remove(self_);
				self_ = nullptr;
				return true;
			}

		private:
			spd::Ref<actors::Char> owner_;
			spd::Ref<actors::Char> target_;
		};

		if (owner->weak_from_this().expired() ||
		    target->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Crossbow::accuracyFactor: a combatant has no shared owner, "
				"so Java's actor reference cannot be held");
		}
		const spd::Ref<KillCreditActor> actor = spd::makeRef<KillCreditActor>(
			owner->shared_from_this(), target->shared_from_this());
		actor->self_ = actor;
		actors::Actor::add(actor);
		return std::numeric_limits<float>::infinity();
	}
	return MeleeWeapon::accuracyFactor(owner, target);
}

// Java (:84-107).
int Crossbow::proc(actors::Char* attacker, actors::Char* defender,
                   int damage) {
	const int dmg = MeleeWeapon::proc(attacker, defender, damage);

	// stronger elastic effect
	if (Dungeon::hero != nullptr && attacker == Dungeon::hero.get() &&
	    Dungeon::hero->buff(kChargedShot) != nullptr &&
	    // not proccing from a dart
	    Dungeon::hero->belongings.attackingWeapon() != nullptr &&
	    Dungeon::hero->belongings.attackingWeapon().get() ==
		    static_cast<items::KindOfWeapon*>(this)) {
		// trace a ballistica to our target (which will also extend past them)
		const mechanics::Ballistica first(
			attacker->pos, defender->pos, mechanics::Ballistica::STOP_TARGET);
		if (!first.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"Crossbow::proc: Ballistica.collisionPos is null");
		}
		// trim it to just be the part that goes past them
		const mechanics::Ballistica trajectory(
			*first.collisionPos, first.path.get(first.path.size() - 1),
			mechanics::Ballistica::PROJECTILE);
		// knock them back along that ballistica
		wands::WandOfBlastWave::throwChar(*defender, trajectory, 4, true,
		                                 true, this);
		attacker->buff(kChargedShot)->detach();
	}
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
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Crossbow::duelistAbility: hero is null (Java NPE'd at hero.buff, "
			"Crossbow.java:143)");
	}
	if (hero->buff(kChargedShot) != nullptr) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_cant_use"));
		return;
	}

	beforeAbilityUsed(hero, nullptr);
	actors::buffs::Buff::affect<ChargedShot>(hero->shared_from_this(),
	                                         kChargedShot);
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}
	hero->next();
	afterAbilityUsed(hero);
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
