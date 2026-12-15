// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.Shockwave (SPN v4.0.3), implementation. Shockwave.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Shockwave.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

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
//
// ORDER NOTE: Java charges the armor before the cone effect. ClassArmor is
// unported, so the armor statements are a loud refusal; it is emitted after
// the representable hero-side code so that code still runs (Shockwave.h).
void Shockwave::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	(void)armor;  // only the loud refusal below would touch it.

	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}
	if (target == hero.pos) {
		// Java: GLog.w(Messages.get(this, "self_target")); -- unported log.
		return;
	}
	hero.busy();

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
			// Java: int scalingStr = hero.STR()-10;
			// int damage = Hero.heroDamageIntRange(
			//     5 + scalingStr, 10 + 2*scalingStr);
			// damage = Math.round(damage * (1f + 0.2f*SHOCK_FORCE points));
			// damage -= ch.drRoll();
			// if (STRIKING_WAVE points == 4)
			//     Buff.affect(hero, Talent.StrikingWaveTracker.class, 0f);
			// if (Random.Int(10) < 3*STRIKING_WAVE points) {
			//     boolean wasEnemy = ch.alignment == ENEMY
			//         || (ch instanceof Mimic && ch.alignment == NEUTRAL);
			//     damage = hero.attackProc(ch, damage);
			//     ch.damage(damage, hero);
			//     if (hero.subClass == GLADIATOR && wasEnemy)
			//         Buff.affect(hero, Combo.class).hit(ch);
			// } else ch.damage(damage, hero);
			// if (ch.isAlive()) {
			//     if (Random.Int(4) < SHOCK_FORCE points)
			//         Buff.affect(ch, Paralysis.class, 5f);
			//     else Buff.affect(ch, Cripple.class, 5f);
			// }
			items::unportedMethod("Shockwave::activate(damage roll)",
			                      "Hero::heroDamageIntRange");
		}
	}

	// Java: Invisibility.dispel(); hero.spendAndNext(Actor.TICK); -- the
	// callback tail, unreachable while the cone can hold an enemy. Kept in
	// the comments above; the armor refusal below is the end of the ported
	// path.

	// LOUD STUB: armor.charge -= chargeUse(hero);
	items::unportedMethod("Shockwave::activate(armor)",
	                      "ClassArmor::charge");
}

// Java (:159-162).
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
