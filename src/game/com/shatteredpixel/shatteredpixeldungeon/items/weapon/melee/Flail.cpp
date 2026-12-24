// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Flail (SPN v4.0.3), implementation. Flail.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Flail.h"

#include <cstring>
#include <limits>
#include <memory>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Flail";
// Nested class: Java's binary name ('$') is canonical everywhere.
const char* const kSpinName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Flail$SpinAbilityTracker";
// Java's anonymous Actor in accuracyFactor().
const char* const kSpinResetActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Flail$1";

// Java (:57): private static int spinBoost = 0. File-local because only this
// translation unit touches it (Java's private static is the same scope).
int gSpinBoost = 0;

}  // namespace

// Java (:143-194): public static class SpinAbilityTracker extends
// FlavourBuff.
class Flail::SpinAbilityTracker : public actors::buffs::FlavourBuff {
public:
	// Java's instance initializer (:145-147).
	SpinAbilityTracker() {
		type = buffType::POSITIVE;
	}

	// Java (:149): public int spins = 0.
	int spins = 0;

	// Java (:151-154): BuffIndicator.DUEL_SPIN. BuffIndicator.h is not owned
	// by this wave, so the constant lives here as Java's verbatim id (62)
	// until the UI batch adds it there.
	int32_t icon() override {
		return 62;  // BuffIndicator.DUEL_SPIN (BuffIndicator.java:115)
	}

	// Java (:156-169) tintIcon(Image) is skipped: the noosa Image layer is
	// unported and Buff::tintIcon is the no-op default.

	// Java (:171-174).
	float iconFadePercent() override {
		return spd::Math::max(0.0f, (3.0f - visualcooldown()) / 3.0f);
	}

	// Java (:176-179).
	spd::String desc() override {
		return messages::Messages::get(
			messageClass(), "desc",
			spd::Math::round((spins / 3.0f) * 100.0f), dispTurns());
	}

	// Java (:181): public static String SPINS = "spins";
	static constexpr const char* SPINS = "spins";

	// Java (:183-193).
	void storeInBundle(spd::Bundle& bundle) const override {
		FlavourBuff::storeInBundle(bundle);
		bundle.putInt(SPINS, spins);
	}

	void restoreFromBundle(spd::Bundle& bundle) override {
		FlavourBuff::restoreFromBundle(bundle);
		spins = bundle.getInt(SPINS);
	}

	const char* javaClassName() const override {
		return kSpinName;
	}

	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kSpinName) == 0 ||
		       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
	}

	const messages::MessageClass* messageClass() const override {
		static const messages::MessageClass kChain{
			kSpinName, actors::buffs::FlavourBuff::messageClass()};
		return &kChain;
	}
};

// Java (:41-49). image_ and hitSound are unported asset ids (see the header).
Flail::Flail() {
	image_ = sprites::ItemSpriteSheet::FLAIL;
	hitSoundPitch = 0.8f;
	tier = 4;
	ACC = 0.8f;  // 0.8x accuracy
	// Java's comment: also cannot surprise attack, see Hero.canSurpriseAttack.
}

// Java (:51-55): round(7*(tier+1)) base, lvl*round(1.6*(tier+1)) scaling.
int Flail::max(int32_t lvl) {
	return spd::Math::round(7.0f * (tier + 1)) +
	       lvl * spd::Math::round(1.6f * (tier + 1));
}

// Java (:59-65).
int Flail::damageRoll(actors::Char* owner) {
	const int dmg = MeleeWeapon::damageRoll(owner) + gSpinBoost;
	if (gSpinBoost > 0) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
	}
	gSpinBoost = 0;
	return dmg;
}

// Java (:67-94).
float Flail::accuracyFactor(actors::Char* owner, actors::Char* target) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Flail::accuracyFactor: owner is null (Java NPE'd at owner.buff, "
			"Flail.java:69)");
	}
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Flail::accuracyFactor: target is null (Java NPE'd at "
			"target.isAlive, Flail.java:77)");
	}
	const spd::Ref<actors::buffs::Buff> spinBase = owner->buff(kSpinName);
	if (spinBase != nullptr && gSpinBoost == 0) {
		// Java's anonymous VFX-priority Actor (:72-83): after the attack it
		// clears the boost and credits an ability kill if the target died.
		class SpinResetActor : public actors::Actor {
		public:
			SpinResetActor(const spd::Ref<actors::Char>& owner,
			               const spd::Ref<actors::Char>& target)
				: owner_(owner), target_(target) {
				actPriority_ = VFX_PRIO;
			}

			const char* javaClassName() const override {
				return kSpinResetActorName;
			}

			spd::Ref<actors::Actor> self_;

		protected:
			bool act() override {
				gSpinBoost = 0;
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
				"Flail::accuracyFactor: a combatant has no shared owner, so "
				"Java's actor reference cannot be held");
		}
		const spd::Ref<SpinResetActor> actor =
			spd::makeRef<SpinResetActor>(owner->shared_from_this(),
			                             target->shared_from_this());
		actor->self_ = actor;
		actors::Actor::add(actor);

		// we detach and calculate bonus here in case the attack misses
		const spd::Ref<SpinAbilityTracker> spin =
			std::static_pointer_cast<SpinAbilityTracker>(spinBase);
		spin->detach();
		// +(8+2*lvl) damage per spin, roughly +40% base damage, +45% scaling
		// so +120% base dmg, +135% scaling at 3 spins
		gSpinBoost = spin->spins * augment.damageFactor(8 + 2 * buffedLvl());
		return std::numeric_limits<float>::infinity();
	} else if (gSpinBoost != 0) {
		return std::numeric_limits<float>::infinity();
	}
	return MeleeWeapon::accuracyFactor(owner, target);
}

// Java (:96-103).
int Flail::baseChargeUse(actors::hero::Hero* hero,
                         actors::Char* target) {
	(void)hero;
	(void)target;
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kSpinName) != nullptr) {
		return 0;
	}
	return 1;
}

// Java (:105-127).
void Flail::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Flail::duelistAbility: hero is null (Java NPE'd at hero.buff, "
			"Flail.java:108)");
	}
	spd::Ref<SpinAbilityTracker> spin =
		std::static_pointer_cast<SpinAbilityTracker>(hero->buff(kSpinName));
	if (spin != nullptr && spin->spins >= 3) {
		utils::GLog::w(messages::Messages::get(messageClass(), "spin_warn"));
		return;
	}

	beforeAbilityUsed(hero, nullptr);
	if (spin == nullptr) {
		spin = actors::buffs::Buff::affect<SpinAbilityTracker>(
			hero->shared_from_this(), kSpinName, 3.0f);
	}

	spin->spins++;
	actors::buffs::Buff::prolong<SpinAbilityTracker>(
		hero->shared_from_this(), kSpinName, 3.0f);
	watabou::noosa::Sample::instance().play(
		Assets::Sounds::CHAINS, 1.0f, 0.9f + 0.1f * static_cast<float>(spin->spins));
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}
	hero->spendAndNext(actors::Actor::TICK);
	ui::BuffIndicator::refreshHero();

	afterAbilityUsed(hero);
}

// Java (:129-137).
spd::String Flail::abilityInfo() {
	const int dmgBoost = levelKnown ? 8 + 2 * buffedLvl() : 8;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               augment.damageFactor(dmgBoost));
}

// Java (:139-141).
spd::String Flail::upgradeAbilityStat(int32_t level) {
	return spd::String("+") + spd::String(
		std::to_string(augment.damageFactor(8 + 2 * level)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Flail::javaClassName() const {
	return kName;
}

const messages::MessageClass* Flail::staticMessageClass() {
	static const messages::MessageClass kFlailClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kFlailClass;
}

const messages::MessageClass* Flail::messageClass() const {
	return staticMessageClass();
}

bool Flail::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Flail",
	Flail);
const bool kRegisteredSpin = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Flail$SpinAbilityTracker",
	Flail::SpinAbilityTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
