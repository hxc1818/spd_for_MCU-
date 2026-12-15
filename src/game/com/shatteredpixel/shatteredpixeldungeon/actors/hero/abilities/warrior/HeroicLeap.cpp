// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.HeroicLeap (SPN v4.0.3), implementation. HeroicLeap.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/HeroicLeap.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/utils/PathFinder.h"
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
	"HeroicLeap";
const char* const kDoubleJumpTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"HeroicLeap$DoubleJumpTracker";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";

// Buff::prolong needs the shared reference Java's GC always had.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); the buff factory needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java unboxes Ballistica.collisionPos (an Integer) without a check.
int32_t requireCollisionPos(const mechanics::Ballistica& route,
                            const char* where) {
	if (!route.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Ballistica.collisionPos is null (Java unboxed it)", where);
	}
	return *route.collisionPos;
}

}  // namespace

const char* DoubleJumpTracker::javaClassName() const {
	return kDoubleJumpTracker;
}

bool DoubleJumpTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDoubleJumpTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DoubleJumpTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDoubleJumpTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:47-49).
HeroicLeap::HeroicLeap() {
	baseChargeUse = 35.0f;
}

// Java (:51-54).
spd::String HeroicLeap::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:56-64). Math.pow is double in Java; the compound assignment narrows.
float HeroicLeap::chargeUse(Hero& hero) {
	float charge = ArmorAbility::chargeUse(hero);
	if (hero.buff(kDoubleJumpTracker) != nullptr) {
		// reduced charge use by 16%/30%/41%/50%
		charge = static_cast<float>(
			static_cast<double>(charge) *
			spd::Math::pow(
				0.84, static_cast<double>(
				          hero.pointsInTalent(Talent::DOUBLE_JUMP))));
	}
	return charge;
}

// Java (:66-134).
//
// ORDER NOTE: Java charges the armor before the jump callback. ClassArmor is
// unported, so the armor statements are a loud refusal; it is emitted after
// the representable hero-side code so that code still runs (see HeroicLeap.h).
void HeroicLeap::activate(items::armor::ClassArmor& armor, Hero& hero,
                          int32_t target) {
	(void)armor;  // only the loud refusal below would touch it.

	// Java's `Integer target` is null or a cell; the port's sentinel for
	// null is a negative value (cell indexes are non-negative).
	if (target >= 0) {
		if (hero.rooted) {
			scenes::PixelScene::shake(1, 1.0f);
			return;
		}

		mechanics::Ballistica route(
			hero.pos, target,
			mechanics::Ballistica::STOP_TARGET |
				mechanics::Ballistica::STOP_SOLID);
		int32_t cell = requireCollisionPos(route, "HeroicLeap::activate");

		// can't occupy the same cell as another char, so move back one.
		int32_t backTrace = route.dist - 1;
		while (Actor::findChar(cell) != nullptr && cell != hero.pos) {
			cell = route.path.get(backTrace);
			backTrace--;
		}

		hero.busy();

		// Java: hero.sprite.jump(hero.pos, cell, new Callback() {...}) -- the
		// jump is an animation and CharSprite is unported, so the callback
		// body runs inline (WandOfBlastWave's Pushing precedent).
		hero.move(cell);
		levels::Level& level = requireLevel("HeroicLeap::activate");
		level.occupyCell(hero);
		Dungeon::observe();
		// Java: GameScene.updateFog(); -- rendering only, skipped.

		for (int32_t i : watabou::utils::PathFinder::NEIGHBOURS8) {
			Char* const mob = Actor::findChar(hero.pos + i);
			if (mob != nullptr && mob != &hero &&
			    mob->alignment != Char::Alignment::ALLY) {
				if (hero.hasTalent(Talent::BODY_SLAM)) {
					// Java: int damage = Hero.heroDamageIntRange(
					//     points, 4*points);
					// damage += Math.round(hero.drRoll()*0.25f*points);
					// damage -= mob.drRoll();
					// mob.damage(damage, hero);
					items::unportedMethod("HeroicLeap::activate(Body Slam)",
					                      "Hero::heroDamageIntRange");
				}
				if (mob->pos == hero.pos + i &&
				    hero.hasTalent(Talent::IMPACT_WAVE)) {
					mechanics::Ballistica trajectory(
						mob->pos, mob->pos + i,
						mechanics::Ballistica::MAGIC_BOLT);
					const int32_t strength =
						1 + hero.pointsInTalent(Talent::IMPACT_WAVE);
					items::wands::WandOfBlastWave::throwChar(
						*mob, trajectory, strength, true, true, this);
					if (watabou::utils::Random::Int(4) <
					    hero.pointsInTalent(Talent::IMPACT_WAVE)) {
						buffs::Buff::prolong<buffs::Vulnerable>(
							requireCharRef(*mob, "HeroicLeap::activate"),
							kVulnerable, 5.0f);
					}
				}
			}
		}

		// Java: WandOfBlastWave.BlastWave.blast(dest); -- the ripple Image
		// effect is unported (visual only).
		scenes::PixelScene::shake(2, 0.5f);

		buffs::Invisibility::dispel();
		hero.spendAndNext(Actor::TICK);

		if (hero.buff(kDoubleJumpTracker) != nullptr) {
			hero.buff(kDoubleJumpTracker)->detach();
		} else if (hero.hasTalent(Talent::DOUBLE_JUMP)) {
			buffs::Buff::affect<DoubleJumpTracker>(
				requireCharRef(hero, "HeroicLeap::activate"),
				kDoubleJumpTracker, 3.0f);
		}

		// LOUD STUB: armor.charge -= chargeUse(hero); armor.updateQuickslot();
		items::unportedMethod(
			"HeroicLeap::activate(armor)",
			"ClassArmor::charge and ClassArmor::updateQuickslot");
	}
}

// Java (:143-146).
std::vector<Talent> HeroicLeap::talents() {
	return {Talent::BODY_SLAM, Talent::IMPACT_WAVE, Talent::DOUBLE_JUMP,
	        Talent::HEROIC_ENERGY};
}

const char* HeroicLeap::javaClassName() const {
	return kName;
}

const messages::MessageClass* HeroicLeap::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredHeroicLeap = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"HeroicLeap",
	HeroicLeap);
const bool kRegisteredDoubleJumpTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"HeroicLeap$DoubleJumpTracker",
	DoubleJumpTracker);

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
