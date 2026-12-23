// SPD-MCU -- port of ...actors.mobs.DM100. See DM100.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM100.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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

// Java: new LightningBolt() -- DM100's static nested marker class. There is no
// C++ class hierarchy for it; damage() identifies the source by this exact
// dotted name (Char::DamageSource's -fno-rtti token).
const char* const kLightningBolt =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100$LightningBolt";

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
// Java's || short-circuits, so the bolt is only cast when the melee answer is
// false. MAGIC_BOLT = STOP_CHARS | STOP_SOLID: the enemy itself (an Actor at
// enemy.pos) is the usual collision; a wall or another char short of it makes
// the second term false. Mob::canAttack() already refuses a null enemy/level.
bool DM100::canAttack(Char* enemy) {
	if (Mob::canAttack(enemy)) {
		return true;
	}
	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	// Java: Integer collisionPos == int enemy.pos -- unboxing. The port's
	// constructor always sets collisionPos, but the optional is empty for a
	// hypothetical null, which Java would NPE on.
	return bolt.collisionPos.has_value() && *bolt.collisionPos == enemy->pos;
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
//           if (enemy.sprite.visible) { /* SparkParticle burst + flash */ }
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
// The two-branch decision is now exact: the Ballistica trajectory says
// whether the bolt reaches (collisionPos == enemy.pos). Java's || still
// short-circuits, so adjacent targets never build a trajectory.
//
// PORTED in the zap branch: spend(TIME_TO_ZAP), Invisibility::dispel,
// Char::hit, the NormalIntRange(3, 10) draw, enemy.damage with the
// LightningBolt source token, PixelScene::shake (a no-op with no Camera).
//
// GUARDED (unported dependencies, each by its exact Java condition):
//   * AscensionChallenge::statModifier(this): exactly 1 when there is no hero
//     or the hero carries no AscensionChallenge (as in Slime/Mob); a hero
//     with it needs the unported modifiers map -> refuse.
//   * the SparkParticle/flash block and the miss showStatus line: sprite VFX.
//     A non-null sprite refuses; the headless null sprite is Java's no-op.
//   * the hero-killed tail (Badges/Dungeon.fail/GLog) -> refuse.
//   * the final sprite.zap branch: with a null sprite Java's condition is
//     false and it returns true; a non-null sprite refuses.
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

	// Java: the second disjunct -- the bolt does not reach -> melee.
	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	if (!bolt.collisionPos.has_value() || *bolt.collisionPos != enemy->pos) {
		return Mob::doAttack(enemy);
	}

	// Java's else branch: the bolt reaches.
	spend(TIME_TO_ZAP);
	buffs::Invisibility::dispel(*this);

	if (Char::hit(this, enemy, true)) {
		int32_t dmg = Random::NormalIntRange(3, 10);

		// Java: dmg = Math.round(dmg * AscensionChallenge.statModifier(this));
		dmg = spd::Math::round(static_cast<float>(dmg) *
		                       buffs::AscensionChallenge::statModifier(*this));

		enemy->damage(dmg, Char::DamageSource(kLightningBolt));

		// Java: if (enemy.sprite.visible) {
		//           enemy.sprite.centerEmitter().burst(SparkParticle.FACTORY, 3);
		//           enemy.sprite.flash();
		//       }
		if (enemy->sprite != nullptr && enemy->sprite->visible) {
			if (watabou::noosa::particles::Emitter* const emitter =
				    enemy->sprite->centerEmitter()) {
				emitter->burst(
					effects::particles::SparkParticle::FACTORY, 3);
			}
			enemy->sprite->flash();
		}

		if (enemy == Dungeon::heroChar()) {
			scenes::PixelScene::shake(2.0f, 0.3f);
			if (!enemy->isAlive()) {
				// Java: Badges.validateDeathFromEnemyMagic();
				//       Dungeon.fail( this );
				//       GLog.n( Messages.get(this, "zap_kill") );
				Badges::validateDeathFromEnemyMagic();
				Dungeon::fail(spd::findClass(javaClassName()));
				utils::GLog::n(messages::Messages::get(messageClass(),
				                                     "zap_kill"));
			}
		}
	} else {
		// Java: enemy.sprite.showStatus(NEUTRAL, enemy.defenseVerb());
		if (enemy->sprite != nullptr) {
			enemy->sprite->showStatus(sprites::CharSprite::NEUTRAL,
			                          enemy->defenseVerb());
		}
	}

	// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible)) {
	// sprite.zap(enemy.pos); return false; } else return true;
	// Mob::sprite() (Java's method) hides Char's `sprite` field, so read the
	// field through a base-qualified cast; calling sprite() would refuse.
	sprites::CharSprite* const selfSprite = static_cast<Char&>(*this).sprite;
	if (selfSprite != nullptr) {
		bool visible = selfSprite->visible;
		if (!visible) {
			if (enemy->sprite == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"DM100::doAttack(): enemy.sprite is null (Java NPEs at "
					"enemy.sprite.visible, DM100.java:121)");
			}
			visible = enemy->sprite->visible;
		}
		if (visible) {
			selfSprite->zap(enemy->pos);
			return false;
		}
	}
	return true;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
