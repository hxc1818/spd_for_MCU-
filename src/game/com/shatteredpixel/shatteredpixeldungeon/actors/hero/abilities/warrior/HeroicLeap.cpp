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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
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
void HeroicLeap::activate(items::armor::ClassArmor& armor, Hero& hero,
                          int32_t target) {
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

		armor.charge -= chargeUse(hero);
		items::Item::updateQuickslot();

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
					const int32_t points =
						hero.pointsInTalent(Talent::BODY_SLAM);
					int32_t damage = Hero::heroDamageIntRange(
						points, 4 * points);
					damage += Math::round(static_cast<float>(hero.drRoll()) *
					                      0.25f * static_cast<float>(points));
					damage -= mob->drRoll();
					mob->damage(damage, Char::DamageSource(hero));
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
	}
}

// Java (:143-146).
// Java (:139): HeroIcon::HEROIC_LEAP.
int32_t HeroicLeap::icon() {
	return ui::HeroIcon::HEROIC_LEAP;
}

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
