// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.Shockwave (SPN v4.0.3), implementation. Shockwave.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Shockwave.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Combo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace warrior {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Shockwave";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kCombo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kStrikingWaveTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"StrikingWaveTracker";

// Java: `ch instanceof Mimic` -- Mimic has three concrete subclasses and no
// RTTI seam, so the exact class names are compared (the Challenge precedent).
bool isMimic(const Char& ch) {
	const char* const n = ch.javaClassName();
	return std::strcmp(n, kMimic) == 0 || std::strcmp(n, kGoldenMimic) == 0 ||
	       std::strcmp(n, kCrystalMimic) == 0;
}

// Buff factories take a Ref<Char> because Char is Ref-owned (the Guard.cpp
// convention): a Char without a shared owner refuses instead of letting
// shared_from_this terminate.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

// Java unboxes Ballistica.collisionPos (an Integer) without a check.
int32_t requireCollisionPos(const mechanics::Ballistica& ray,
                            const char* where) {
	if (!ray.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Ballistica.collisionPos is null (Java unboxed it)", where);
	}
	return *ray.collisionPos;
}

}  // namespace

// Java's instance initializer (:52-54).
Shockwave::Shockwave() {
	baseChargeUse = 35.0f;
}

// Java (:56-59).
spd::String Shockwave::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:61-64).
int32_t Shockwave::targetedPos(Char& user, int32_t dst) {
	mechanics::Ballistica ray(
		user.pos, dst,
		mechanics::Ballistica::STOP_SOLID |
			mechanics::Ballistica::STOP_TARGET);
	return requireCollisionPos(ray, "Shockwave::targetedPos");
}

// Java (:66-152).
void Shockwave::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}
	if (target == hero.pos) {
		utils::GLog::w(messages::Messages::get(messageClass(), "self_target"));
		return;
	}
	hero.busy();

	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	mechanics::Ballistica aim(hero.pos, target,
	                          mechanics::Ballistica::WONT_STOP);

	const int32_t maxDist = 5 + hero.pointsInTalent(Talent::EXPANDING_WAVE);
	const int32_t dist = spd::Math::min(aim.dist, maxDist);

	mechanics::ConeAOE cone(
		aim, static_cast<float>(dist),
		60.0f + 15.0f * hero.pointsInTalent(Talent::EXPANDING_WAVE),
		mechanics::Ballistica::STOP_SOLID |
			mechanics::Ballistica::STOP_TARGET);

	// Java: for (Ballistica ray : cone.outerRays)
	//     hero.sprite.parent.recycle(MagicMissile.class).reset(...); --
	// MagicMissile and CharSprite are unported (visual only), skipped.

	// Java: hero.sprite.zap(target); Sample.INSTANCE.play(...); -- sprite and
	// audio only, skipped.
	scenes::PixelScene::shake(2, 0.5f);

	// Java: MagicMissile.boltFromChar(..., new Callback() { call() { ... }})
	// -- the bolt animation is unported; the callback body runs inline
	// (WandOfBlastWave's Pushing precedent).
	for (int32_t cell : cone.cells) {
		Char* const ch = Actor::findChar(cell);
		if (ch != nullptr && ch->alignment != hero.alignment) {
			const int32_t scalingStr = hero.STR() - 10;
			int32_t damage = Hero::heroDamageIntRange(
				5 + scalingStr, 10 + 2 * scalingStr);
			damage = Math::round(
				static_cast<float>(damage) *
				(1.0f +
				 0.2f *
				     static_cast<float>(
				         hero.pointsInTalent(Talent::SHOCK_FORCE))));
			damage -= ch->drRoll();

			if (hero.pointsInTalent(Talent::STRIKING_WAVE) == 4) {
				buffs::Buff::affect<talent::StrikingWaveTracker>(
					requireCharRef(hero, "Shockwave::activate"),
					kStrikingWaveTracker, 0.0f);
			}

			if (watabou::utils::Random::Int(10) <
			    3 * hero.pointsInTalent(Talent::STRIKING_WAVE)) {
				const bool wasEnemy =
					ch->alignment == Char::Alignment::ENEMY ||
					(isMimic(*ch) &&
					 ch->alignment == Char::Alignment::NEUTRAL);
				damage = hero.attackProc(ch, damage);
				ch->damage(damage, Char::DamageSource(hero));
				if (hero.subClass == HeroSubClass::GLADIATOR && wasEnemy) {
					buffs::Buff::affect<buffs::Combo>(
						requireCharRef(hero, "Shockwave::activate(Combo)"),
						kCombo)
						->hit(*ch);
				}
			} else {
				ch->damage(damage, Char::DamageSource(hero));
			}
			if (ch->isAlive()) {
				if (watabou::utils::Random::Int(4) <
				    hero.pointsInTalent(Talent::SHOCK_FORCE)) {
					buffs::Buff::affect<buffs::Paralysis>(
						requireCharRef(*ch, "Shockwave::activate"),
						kParalysis, 5.0f);
				} else {
					buffs::Buff::affect<buffs::Cripple>(
						requireCharRef(*ch, "Shockwave::activate"),
						kCripple, 5.0f);
				}
			}
		}
	}

	// Java: Invisibility.dispel(); hero.spendAndNext(Actor.TICK);
	buffs::Invisibility::dispel();
	hero.spendAndNext(Actor::TICK);
}

// Java (:159-162).
// Java (:155): HeroIcon::SHOCKWAVE.
int32_t Shockwave::icon() {
	return ui::HeroIcon::SHOCKWAVE;
}

std::vector<Talent> Shockwave::talents() {
	return {Talent::EXPANDING_WAVE, Talent::STRIKING_WAVE, Talent::SHOCK_FORCE,
	        Talent::HEROIC_ENERGY};
}

const char* Shockwave::javaClassName() const {
	return kName;
}

const messages::MessageClass* Shockwave::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredShockwave = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Shockwave",
	Shockwave);

}  // namespace

}  // namespace warrior
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
