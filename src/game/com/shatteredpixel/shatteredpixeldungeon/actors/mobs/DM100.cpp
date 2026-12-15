// SPD-MCU -- port of ...actors.mobs.DM100. See DM100.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM100.h"

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100", DM100);
}  // namespace

// Java's instance initializer (:44-58).
DM100::DM100() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.DM100Sprite";

	HP = HT = 20;
	defenseSkill_ = 8;

	EXP = 6;
	maxLvl = 13;

	lootCategory = items::Generator::Category::SCROLL;
	lootChance_ = 0.25f;

	properties_.add(Char::Property::ELECTRIC);
	properties_.add(Char::Property::INORGANIC);
}

const char* DM100::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 2, 8 ); (:62)
int32_t DM100::damageRoll() {
	return Random::NormalIntRange(2, 8);
}

// Java: return 11; (:67)
int32_t DM100::attackSkill(Char* target) {
	(void)target;
	return 11;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 4); (:72)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right.
int32_t DM100::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 4);
}

// Java: @Override protected boolean canAttack(Char enemy) (:75-79)
//   return super.canAttack(enemy)
//           || new Ballistica(pos, enemy.pos, Ballistica.MAGIC_BOLT)
//                  .collisionPos == enemy.pos;
//
// The second term can only WIDEN the query: it turns a melee "no" into a
// "yes" when the bolt reaches. The Ballistica trajectory is unported
// (Ballistica.h ports only the collision constants), so it cannot be
// evaluated. Return Mob::canAttack() -- the melee answer -- and document that
// the bolt-reach case is not represented until Ballistica is ported.
bool DM100::canAttack(Char* enemy) {
	return Mob::canAttack(enemy);
}

// Java: @Override protected boolean doAttack(Char enemy) (:84-128)
//   if (Dungeon.level.adjacent(pos, enemy.pos)
//           || new Ballistica(pos, enemy.pos, MAGIC_BOLT).collisionPos
//                  != enemy.pos) {
//       return super.doAttack(enemy);
//   } else {
//       spend(TIME_TO_ZAP);
//       Invisibility.dispel(this);
//       if (hit(this, enemy, true)) {
//           int dmg = Random.NormalIntRange(3, 10);
//           dmg = Math.round(dmg * AscensionChallenge.statModifier(this));
//           enemy.damage(dmg, new LightningBolt());
//           if (enemy.sprite.visible) {  // SparkParticle burst + flash
//           if (enemy == Dungeon.hero) {
//               PixelScene.shake(2, 0.3f);
//               if (!enemy.isAlive()) {
//                   Badges.validateDeathFromEnemyMagic();
//                   Dungeon.fail(this);
//                   GLog.n(Messages.get(this, "zap_kill"));
//               }
//           }
//       } else {
//           enemy.sprite.showStatus(NEUTRAL, enemy.defenseVerb());
//       }
//       if (sprite != null && (sprite.visible || enemy.sprite.visible)) {
//           sprite.zap(enemy.pos);
//           return false;
//       } else {
//           return true;
//       }
//   }
//
// Only the adjacent case is decidable: it always calls super.doAttack. A
// non-adjacent target needs the Ballistica trajectory to know whether the
// bolt reaches (collisionPos == enemy.pos); guessing would run zap damage in
// cases Java attacks in melee, or the reverse. Refuse loudly instead.
//
// What the else branch's pieces would need:
//   * spend(TIME_TO_ZAP) and Invisibility::dispel(*this) are portable;
//   * Char::hit() is portable;
//   * int dmg = Random.NormalIntRange(3, 10) is portable, but
//     AscensionChallenge::statModifier(this) is unported -- guard as in
//     Slime.cpp (1 without the buff, refuse when a hero carries it);
//   * enemy.damage(dmg, new LightningBolt()) uses the LightningBolt marker
//     identity (:82), spelled Char::DamageSource(
//     "...actors.mobs.DM100$LightningBolt") -- no C++ class hierarchy;
//   * the SparkParticle/flash block (:102-105) and the showStatus line (:118)
//     are sprite VFX (the headless sprite is null);
//   * PixelScene::shake() exists, but the hero-killed tail (:111-115) needs
//     Badges, Dungeon::fail and GLog, which are unported;
//   * the final sprite.zap branch (:121-126) is sprite-only: with a null
//     sprite Java's condition is false and it returns true.
bool DM100::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "DM100::doAttack(): enemy is null");
	}
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "DM100::doAttack(): Dungeon.level is null");
	}

	// Java: Dungeon.level.adjacent(pos, enemy.pos) -- the first disjunct.
	if (Dungeon::level->adjacent(pos, enemy->pos)) {
		return Mob::doAttack(enemy);
	}

	// Java's else branch is entered only when the bolt reaches. The
	// trajectory is unported, so neither outcome can be chosen faithfully.
	spd::throwJavaException(
		"UnsupportedOperationException",
		"DM100::doAttack() is not implemented yet: for a non-adjacent "
		"target the collision test needs the Ballistica trajectory "
		"(Ballistica.java), which is not ported (DM100.java:87-128)");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
