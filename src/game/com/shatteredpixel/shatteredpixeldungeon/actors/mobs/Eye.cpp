// SPD-MCU -- port of ...actors.mobs.Eye. See Eye.h for the scope, the guards
// and the representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Eye.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye";

// -fno-rtti: exact dotted names stand in for Java's class literals.
const char* const kDeathGaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye$DeathGaze";
const char* const kWandOfDisintegration =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfDisintegration";
const char* const kDisintegrationTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
const char* const kDewdrop =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// Java: private static final String BEAM_TARGET = "beamTarget";
//       private static final String BEAM_COOLDOWN = "beamCooldown";
//       private static final String BEAM_CHARGED = "beamCharged"; (:248-250)
const char* const BEAM_TARGET = "beamTarget";
const char* const BEAM_COOLDOWN = "beamCooldown";
const char* const BEAM_CHARGED = "beamCharged";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye", Eye);

// Java: fieldOfView[enemy.pos] (Eye.java:96). Java NPEs/AIOOBEs on a null or
// stale array; the port refuses loudly (same policy as Mob::fovAt).
// Deliberately not named fovAt: Eye is a Mob subclass, so unqualified lookup
// would find Mob's private fovAt(int) and hide this helper (Mob.h is frozen).
bool fieldOfViewAt(const Char& ch, int32_t cell) {
	if (!Dungeon::level ||
	    ch.fieldOfView.size() !=
	        static_cast<size_t>(Dungeon::level->length())) {
		spd::throwJavaException(
			"NullPointerException",
			"Eye: fieldOfView is null or stale for %s (Java NPE'd/AIOOBE'd)",
			ch.javaClassName());
	}
	if (cell < 0 || static_cast<size_t>(cell) >= ch.fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Eye: fieldOfView[%d] outside the %d-cell level", cell,
			static_cast<int>(ch.fieldOfView.size()));
	}
	return ch.fieldOfView[static_cast<size_t>(cell)] != 0;
}

// Java indexes every boolean[] unchecked (heroFOV, flamable). The port keeps
// Java's exception for an out-of-range cell instead of reading out of bounds.
bool boolAt(const BoolArray& a, int32_t cell, const char* what) {
	if (cell < 0 || static_cast<size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "Eye: %s[%d] outside %d cells",
			what, cell, static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(cell)] != 0;
}

// The sprite package is unported. With the headless null sprite the visual
// call is skipped (the established convention); a real sprite refuses.
void skipOrRefuseSprite(const sprites::CharSprite* sprite, const char* method,
                        const char* dependency) {
	if (sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"%s is not implemented yet: it needs %s, which is not ported",
			method, dependency);
	}
}

}  // namespace

// Java's instance initializer (:50-68), plus the resistances block (:269-273).
Eye::Eye() {
	// EyeSprite is unported: spriteClass stays the dotted Java name.
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.EyeSprite";

	HP = HT = 100;
	defenseSkill_ = 20;
	// Java: viewDistance = Light.DISTANCE; -- Light.DISTANCE == 6.
	viewDistance = buffs::Light::DISTANCE;

	EXP = 13;
	maxLvl = 26;

	flying = true;

	// Java: HUNTING = new Hunting(); -- replaces Mob's own Hunting instance.
	HUNTING = spd::makeRef<Hunting>(*this);

	// Java: loot = new Dewdrop(); lootChance = 1f; -- Dewdrop is unported, so
	// Mob's Class slot holds its dotted name (the Spinner/MysteryMeat
	// convention). createLoot() is overridden and refuses the dew branch.
	loot = kDewdrop;
	lootChance_ = 1.0f;

	properties_.add(Char::Property::DEMONIC);

	// Java (:269-273): resistances.add(WandOfDisintegration.class);
	//                resistances.add(DeathGaze.class);
	//                resistances.add(DisintegrationTrap.class);
	resistances.add(spd::String(kWandOfDisintegration));
	resistances.add(spd::String(kDeathGaze));
	resistances.add(spd::String(kDisintegrationTrap));
}

const char* Eye::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 20, 30 ); (:72)
int32_t Eye::damageRoll() {
	return Random::NormalIntRange(20, 30);
}

// Java: return 30; (:77)
int32_t Eye::attackSkill(Char* target) {
	(void)target;
	return 30;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 10); (:82)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. Mob does
// not override drRoll(), so super.drRoll() is Char's.
int32_t Eye::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 10);
}

// Java: @Override protected boolean canAttack(Char enemy) (:90-108)
//   if (beamCooldown == 0) {
//       Ballistica aim = new Ballistica(pos, enemy.pos, STOP_SOLID);
//       if (enemy.invisible == 0 && !isCharmedBy(enemy) && fieldOfView[enemy.pos]
//               && (super.canAttack(enemy)
//                   || aim.subPath(1, aim.dist).contains(enemy.pos))){
//           beam = aim;
//           beamTarget = enemy.pos;
//           return true;
//       } else {
//           //if the beam is charged, it has to attack, will aim at previous
//           //location of target.
//           return beamCharged;
//       }
//   } else {
//       return super.canAttack(enemy);
//   }
bool Eye::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos when it builds the aim.
		spd::throwJavaException("NullPointerException",
		                        "Eye::canAttack(): enemy is null");
	}

	if (beamCooldown == 0) {
		const mechanics::Ballistica aim(pos, enemy->pos,
		                                mechanics::Ballistica::STOP_SOLID);

		// Java's && short-circuits left to right; each term is the same test.
		if (enemy->invisible == 0 && !isCharmedBy(*enemy) &&
		    fieldOfViewAt(*this, enemy->pos) &&
		    (Mob::canAttack(enemy) ||
		     aim.subPath(1, aim.dist).contains(enemy->pos))) {
			beam = aim;
			beamTarget = enemy->pos;
			return true;
		}
		return beamCharged;
	}

	return Mob::canAttack(enemy);
}

// Java: @Override protected boolean act() (:110-123)
//   if (beamCharged && state != HUNTING){
//       beamCharged = false;
//       sprite.idle();
//   }
//   if (beam == null && beamTarget != -1) {
//       beam = new Ballistica(pos, beamTarget, STOP_SOLID);
//       sprite.turnTo(pos, beamTarget);
//   }
//   if (beamCooldown > 0)
//       beamCooldown--;
//   return super.act();
bool Eye::act() {
	if (beamCharged && state != HUNTING) {
		beamCharged = false;
		skipOrRefuseSprite(static_cast<Char&>(*this).sprite,
		                   "Eye::act()", "CharSprite::idle (Eye.java:115)");
	}
	if (!beam.has_value() && beamTarget != -1) {
		beam.emplace(pos, beamTarget, mechanics::Ballistica::STOP_SOLID);
		skipOrRefuseSprite(static_cast<Char&>(*this).sprite, "Eye::act()",
		                   "CharSprite::turnTo (Eye.java:119)");
	}
	if (beamCooldown > 0) {
		beamCooldown--;
	}
	return Mob::act();
}

// Java: @Override protected boolean doAttack(Char enemy) (:125-150)
//   beam = new Ballistica(pos, beamTarget, STOP_SOLID);
//   if (beamCooldown > 0
//           || (!beamCharged && !beam.subPath(1, beam.dist).contains(enemy.pos))) {
//       return super.doAttack(enemy);
//   } else if (!beamCharged){
//       ((EyeSprite)sprite).charge( enemy.pos );
//       spend( attackDelay()*2f );
//       beamCharged = true;
//       return true;
//   } else {
//       spend( attackDelay() );
//       if (Dungeon.level.heroFOV[pos] || Dungeon.level.heroFOV[beam.collisionPos]) {
//           sprite.zap( beam.collisionPos );
//           return false;
//       } else {
//           sprite.idle();
//           deathGaze();
//           return true;
//       }
//   }
bool Eye::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos (or inside super.doAttack when the
		// cooldown short-circuits). Refuse instead of UB.
		spd::throwJavaException("NullPointerException",
		                        "Eye::doAttack(): enemy is null");
	}
	if (!Dungeon::level) {
		// Java NPEs inside Ballistica.build at Dungeon.level.width().
		spd::throwJavaException(
			"NullPointerException",
			"Eye::doAttack(): Dungeon.level is null (Eye.java:128)");
	}

	// Java: beam = new Ballistica(pos, beamTarget, STOP_SOLID); (:128)
	beam.emplace(pos, beamTarget, mechanics::Ballistica::STOP_SOLID);

	// Java's || short-circuits: the trajectory test is skipped on cooldown.
	if (beamCooldown > 0 ||
	    (!beamCharged &&
	     !beam->subPath(1, beam->dist).contains(enemy->pos))) {
		return Mob::doAttack(enemy);
	}

	if (!beamCharged) {
		// Java: ((EyeSprite)sprite).charge( enemy.pos ); (:132) -- visual.
		skipOrRefuseSprite(static_cast<Char&>(*this).sprite, "Eye::doAttack()",
		                   "EyeSprite::charge (Eye.java:132)");
		spend(attackDelay() * 2.0f);
		beamCharged = true;
		return true;
	}

	spend(attackDelay());

	// Java unboxes the nullable Integer collisionPos; the constructor always
	// assigns one, so an empty optional is a port invariant violation, not a
	// reachable game state.
	if (!beam->collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Eye::doAttack(): Ballistica.collisionPos is null "
			"(Eye.java:140 unboxes it)");
	}
	const int32_t collision = *beam->collisionPos;

	levels::Level& level = *Dungeon::level;
	if (boolAt(level.heroFOV, pos, "Dungeon.level.heroFOV") ||
	    boolAt(level.heroFOV, collision, "Dungeon.level.heroFOV")) {
		// Java: sprite.zap(beam.collisionPos); return false; -- the zap
		// animation's onComplete callback calls deathGaze() and next()
		// (EyeSprite.java:127-136). CharSprite is unported, so that callback
		// cannot run; refuse rather than silently skip the gaze.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Eye::doAttack() is not implemented yet: the animated zap needs "
			"EyeSprite::zap and its onComplete callback (Eye.java:141-143), "
			"which are not ported");
	}

	// Java: sprite.idle(); deathGaze(); return true; (:145-147)
	skipOrRefuseSprite(static_cast<Char&>(*this).sprite, "Eye::doAttack()",
	                   "CharSprite::idle (Eye.java:145)");
	deathGaze();
	return true;
}

// Java: @Override public void damage(int dmg, Object src) (:152-156)
//   if (beamCharged) dmg /= 4;
//   super.damage(dmg, src);
void Eye::damage(int32_t dmg, const Char::DamageSource& src) {
	if (beamCharged) {
		dmg /= 4;
	}
	Mob::damage(dmg, src);
}

// Java: @Override public void die(Object cause) (:158-162)
//   flying = false;
//   super.die(cause);
void Eye::die() {
	flying = false;
	Mob::die();
}

// Java: public void deathGaze() (:167-219)
void Eye::deathGaze() {
	if (!beamCharged || beamCooldown > 0 || !beam.has_value()) {
		return;
	}

	beamCharged = false;
	beamCooldown = Random::IntRange(4, 6);

	bool terrainAffected = false;

	buffs::Invisibility::dispel(*this);

	if (!Dungeon::level) {
		// Java NPEs at Dungeon.level.flamable.
		spd::throwJavaException(
			"NullPointerException",
			"Eye::deathGaze(): Dungeon.level is null (Eye.java:179)");
	}
	levels::Level& level = *Dungeon::level;

	for (const int32_t cell : beam->subPath(1, beam->dist)) {
		// Java: if (Dungeon.level.flamable[pos]) {
		//           Dungeon.level.destroy( pos );
		//           GameScene.updateMap( pos );
		//           terrainAffected = true;
		//       } (:179-185)
		if (boolAt(level.flamable, cell, "Dungeon.level.flamable")) {
			level.destroy(cell);
			scenes::GameScene::updateMap(cell);
			terrainAffected = true;
		}

		Char* const ch = Actor::findChar(cell);
		if (ch == nullptr) {
			continue;
		}

		if (Char::hit(this, ch, true)) {
			// Java: int dmg = Random.NormalIntRange( 30, 50 );
			//       dmg = Math.round(dmg * AscensionChallenge.statModifier(this));
			//       (:193-194)
			int32_t dmg = Random::NormalIntRange(30, 50);

			// statModifier is exactly 1 with no hero, or with a hero that
			// carries no AscensionChallenge; a hero WITH the buff needs the
			// unported modifiers map, so refuse (the Shaman/Warlock
			// convention). The RNG draw above happened first, like Java.
			Char* const ascensionHero = Dungeon::heroChar();
			if (ascensionHero != nullptr &&
			    ascensionHero->buff(kAscensionChallenge) != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Eye::deathGaze() is not implemented yet: it needs "
					"AscensionChallenge::statModifier's modifiers map "
					"(AscensionChallenge.java:105-125), which is not ported");
			}
			dmg = spd::Math::round(static_cast<float>(dmg) * 1.0f);

			// Java: ch.damage( dmg, new DeathGaze() ); (:196)
			ch->damage(dmg, Char::DamageSource(kDeathGaze));

			// Java: if (Dungeon.level.heroFOV[pos]) {
			//           ch.sprite.flash();
			//           CellEmitter.center( pos ).burst(PurpleParticle.BURST,
			//               Random.IntRange( 1, 2 ));
			//       } (:198-201)
			if (boolAt(level.heroFOV, cell, "Dungeon.level.heroFOV")) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Eye::deathGaze() is not implemented yet: the hit flash "
					"needs CharSprite::flash and CellEmitter/PurpleParticle "
					"(Eye.java:198-201), which are not ported");
			}

			// Java: if (!ch.isAlive() && ch == Dungeon.hero) {
			//           Badges.validateDeathFromEnemyMagic();
			//           Dungeon.fail( this );
			//           GLog.n( Messages.get(this, "deathgaze_kill") );
			//       } (:203-207)
			// Dungeon.hero is read again here, after the damage, like Java.
			if (!ch->isAlive() && ch == Dungeon::heroChar()) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Eye::deathGaze() is not implemented yet: it needs "
					"Badges::validateDeathFromEnemyMagic, Dungeon::fail and "
					"GLog (Eye.java:203-207), which are not ported");
			}
		} else {
			// Java: ch.sprite.showStatus( CharSprite.NEUTRAL,
			//                             ch.defenseVerb() ); (:209)
			// The headless sprite is null, so there is nothing to draw; a
			// real sprite would need CharSprite::showStatus, unported.
			if (ch->sprite != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Eye::deathGaze() is not implemented yet: the miss "
					"status line needs CharSprite::showStatus and "
					"Char::defenseVerb (Eye.java:209), which are not ported");
			}
		}
	}

	if (terrainAffected) {
		// Java: Dungeon.observe(); (:214). It refreshes the hero's view of the
		// changed map: with no hero there is no view to refresh (Java would
		// NPE), and with a hero the ported observe() is a loud stub.
		if (Dungeon::heroChar() != nullptr) {
			Dungeon::observe();
		}
	}

	beam = std::nullopt;
	beamTarget = -1;
}

// Java: @Override public Item createLoot() (:221-246)
//   //generates an average of 1 dew, 0.25 seeds, and 0.25 stones
//   Item loot;
//   switch(Random.Int(4)){
//       case 0: case 1: default:
//           loot = new Dewdrop();
//           int ofs;
//           do {
//               ofs = PathFinder.NEIGHBOURS8[Random.Int(8)];
//           } while (Dungeon.level.solid[pos + ofs]
//                   && !Dungeon.level.passable[pos + ofs]);
//           if (Dungeon.level.heaps.get(pos+ofs) == null) {
//               Dungeon.level.drop(new Dewdrop(), pos + ofs).sprite.drop(pos);
//           } else {
//               Dungeon.level.drop(new Dewdrop(), pos + ofs).sprite.drop(pos + ofs);
//           }
//           break;
//       case 2:
//           loot = Generator.randomUsingDefaults(Generator.Category.SEED);
//           break;
//       case 3:
//           loot = Generator.randomUsingDefaults(Generator.Category.STONE);
//           break;
//   }
//   return loot;
spd::Ref<items::Item> Eye::createLoot() {
	switch (Random::Int(4)) {
	case 2:
		return items::Generator::randomUsingDefaults(
			items::Generator::Category::SEED);
	case 3:
		return items::Generator::randomUsingDefaults(
			items::Generator::Category::STONE);
	case 0:
	case 1:
	default: {
		if (!Dungeon::level) {
			// Java NPEs at Dungeon.level.solid.
			spd::throwJavaException(
				"NullPointerException",
				"Eye::createLoot(): Dungeon.level is null (Eye.java:231)");
		}
		levels::Level& level = *Dungeon::level;
		int32_t ofs;
		do {
			ofs = PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
			const int32_t at = pos + ofs;
			// Java indexes the level arrays unchecked and throws AIOOBE at
			// the map edge; keep that as a loud exception.
			if (at < 0 || at >= level.length()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Eye::createLoot(): Dungeon.level[%d] outside the "
					"%d-cell level (Eye.java:231)",
					at, level.length());
			}
		} while (level.solid[static_cast<size_t>(pos + ofs)] &&
		         !level.passable[static_cast<size_t>(pos + ofs)]);

		// Java: Dungeon.level.drop(new Dewdrop(), ...).sprite.drop(...).
		// Dewdrop, Level::drop and the Heap sprite are unported.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Eye::createLoot() is not implemented yet: the dew branch needs "
			"Dewdrop, Level::drop and the Heap sprite (Eye.java:232-237), "
			"which are not ported");
	}
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:252-258)
void Eye::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(BEAM_TARGET, beamTarget);
	bundle.putInt(BEAM_COOLDOWN, beamCooldown);
	bundle.putBool(BEAM_CHARGED, beamCharged);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:260-267)
void Eye::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	if (bundle.contains(BEAM_TARGET)) {
		beamTarget = bundle.getInt(BEAM_TARGET);
	}
	beamCooldown = bundle.getInt(BEAM_COOLDOWN);
	beamCharged = bundle.getBoolean(BEAM_CHARGED);
}

// Java: private class Hunting extends Mob.Hunting (:275-285)
//   public boolean act(boolean enemyInFOV, boolean justAlerted) {
//       //even if enemy isn't seen, attack them if the beam is charged
//       if (beamCharged && enemy != null && canAttack(enemy)) {
//           enemySeen = enemyInFOV;
//           return doAttack(enemy);
//       }
//       return super.act(enemyInFOV, justAlerted);
//   }
bool Eye::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (eye_.beamCharged && eye_.enemy != nullptr &&
	    eye_.canAttack(eye_.enemy)) {
		eye_.enemySeen = enemyInFOV;
		return eye_.doAttack(eye_.enemy);
	}
	return Mob::Hunting::act(enemyInFOV, justAlerted);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
