// SPD-MCU -- port of ...actors.mobs.Golem. See Golem.h for the scope, the
// guards and the representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Golem.h"

#include <climits>
#include <cmath>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem";

// Java: private static final String TELEPORTING/SELF_COOLDOWN/ENEMY_COOLDOWN
// (:104-106).
const char* const TELEPORTING = "teleporting";
const char* const SELF_COOLDOWN = "self_cooldown";
const char* const ENEMY_COOLDOWN = "enemy_cooldown";

// -fno-rtti buff queries: the exact dotted Java names (Buff.h's rule).
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem", Golem);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// The headless-observable subset of
//   ScrollOfTeleportation.appear( Char ch, int pos )   (ScrollOfTeleportation
//                                                       .java:292-323)
// ScrollOfTeleportation is unported. Its only gameplay line is
// `ch.move( pos, false )` (Char.move itself calls Level.occupyCell); the rest is
// sprite motion/placement, an AlphaTweener, Speck emitters, camera follow and a
// teleport sound. With the headless null sprite those branches are unreachable,
// so the move is reproduced and a non-null sprite (which would reach them)
// refuses instead of silently dropping the VFX.
void appear(Char& ch, int dest) {
	// Java: ch.sprite.interruptMotion(); (:294)
	if (ch.sprite != nullptr) {
		unportedMethod("ScrollOfTeleportation::appear",
		               "CharSprite::interruptMotion (ScrollOfTeleportation.java:"
		               "294)");
	}

	// Java: the heroFOV sound/emitter checks (:296-302) are audio/visual only.
	ch.move(dest, false);

	// Java: if (ch.pos == pos) { ch.sprite.interruptMotion();
	//                            ch.sprite.place(pos); } (:305-308)
	// Java: if (ch.invisible == 0) { ch.sprite.alpha(0);
	//         ch.sprite.parent.add(new AlphaTweener(...)); } (:310-313)
	// Java: ch.sprite.emitter().start(...) or Camera.main.panFollow(...)
	// (:315-322). All of them are sprite-side; the null sprite skips them.

	if (ch.sprite != nullptr) {
		unportedMethod("ScrollOfTeleportation::appear",
		               "CharSprite::place/alpha/emitter and Camera "
		               "(ScrollOfTeleportation.java:305-322)");
	}
}

}  // namespace

// Java's instance initializer (:43-60).
Golem::Golem() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GolemSprite";

	HP = HT = 120;
	defenseSkill_ = 15;

	EXP = 12;
	maxLvl = 22;

	// Java: loot = Random.oneOf(Generator.Category.WEAPON,
	//                           Generator.Category.ARMOR);
	// The port splits Mob's single Object `loot` into typed slots (Mob.h): a
	// Generator.Category lives in lootCategory. The array order and the one
	// Int(2) draw are Java's.
	items::Generator::Category lootChoices[2] = {
		items::Generator::Category::WEAPON,
		items::Generator::Category::ARMOR,
	};
	lootCategory = Random::oneOf(lootChoices, 2);
	lootChance_ = 0.2f;  // initially, see lootChance()

	properties_.add(Char::Property::INORGANIC);
	properties_.add(Char::Property::LARGE);

	// Java: WANDERING = new Wandering(); HUNTING = new Hunting(); (:58-59)
	WANDERING = spd::makeRef<Wandering>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
}

const char* Golem::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 25, 30 ); (:64)
int32_t Golem::damageRoll() {
	return Random::NormalIntRange(25, 30);
}

// Java: return 28; (:69)
int32_t Golem::attackSkill(Char* target) {
	(void)target;
	return 28;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 12); (:74)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. Mob does not override
// drRoll(), so super.drRoll() is Char's.
int32_t Golem::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 12);
}

// Java: (:77-82)
//   // each drop makes future drops 1/3 as likely
//   return super.lootChance()
//           * (float)Math.pow(1/3f, Dungeon.LimitedDrops.GOLEM_EQUIP.count);
// 1/3f is float division (0.33333334f) widened to double for Math.pow, whose
// result is cast back to float before the multiply.
float Golem::lootChance() {
	const float base = Mob::lootChance();
	const float factor = static_cast<float>(std::pow(
		static_cast<double>(1.0f / 3.0f),
		static_cast<double>(Dungeon::LimitedDrops::GOLEM_EQUIP.count)));
	return base * factor;
}

// Java: @Override public void rollToDropLoot() (:84-88)
//   Imp.Quest.oldProcess( this );
//   super.rollToDropLoot();
// Imp is unported, and oldProcess's conditions read Imp.Quest's static quest
// state (spawned/oldQuest/given/completed/alternative) which cannot be
// evaluated here. Refuse before Mob's loot roll: skipping the quest hook
// silently would lose the DwarfToken drop, and Mob's roll has its own
// unported tails anyway.
void Golem::rollToDropLoot() {
	unportedMethod("Golem::rollToDropLoot()",
	               "Imp::Quest::oldProcess (Golem.java:86)");
}

// Java: (:90-98)
//   Dungeon.LimitedDrops.GOLEM_EQUIP.count++;
//   //uses probability tables for demon halls
//   if (loot == Generator.Category.WEAPON) return Generator.randomWeapon(5, true);
//   else return Generator.randomArmor(5);
spd::Ref<items::Item> Golem::createLoot() {
	Dungeon::LimitedDrops::GOLEM_EQUIP.count++;
	if (lootCategory.has_value() &&
	    *lootCategory == items::Generator::Category::WEAPON) {
		return items::Generator::randomWeapon(5, true);
	}
	return items::Generator::randomArmor(5);
}

// Java: @Override public void storeInBundle(Bundle bundle) (:108-114)
void Golem::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putBool(TELEPORTING, teleporting);
	bundle.putInt(SELF_COOLDOWN, selfTeleCooldown);
	bundle.putInt(ENEMY_COOLDOWN, enemyTeleCooldown);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:116-122)
void Golem::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	teleporting = bundle.getBoolean(TELEPORTING);
	selfTeleCooldown = bundle.getInt(SELF_COOLDOWN);
	enemyTeleCooldown = bundle.getInt(ENEMY_COOLDOWN);
}

// Java: @Override protected boolean act() (:124-140)
//   selfTeleCooldown--;
//   enemyTeleCooldown--;
//   if (teleporting){
//       ((GolemSprite)sprite).teleParticles(false);
//       if (!selfTeleport(target)){
//           //try one more time
//           target = Dungeon.level.randomDestination(this);
//           selfTeleport(target);
//       }
//       teleporting = false;
//       spend(TICK);
//       return true;
//   }
//   return super.act();
bool Golem::act() {
	selfTeleCooldown--;
	enemyTeleCooldown--;

	if (teleporting) {
		// Java: ((GolemSprite)sprite).teleParticles(false); -- a particle
		// burst, no gameplay state. The headless sprite is null; a real one
		// would need the unported GolemSprite.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod("Golem::act()",
			               "GolemSprite::teleParticles(false) "
			               "(Golem.java:129)");
		}

		if (!selfTeleport(target)) {
			// Java: target = Dungeon.level.randomDestination(this);
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"Golem::act(): Dungeon.level is null (Golem.java:132)");
			}
			target = Dungeon::level->randomDestination(this);
			// Java ignores the second result too: if the retry cannot place
			// the Golem, it simply stays put.
			selfTeleport(target);
		}

		teleporting = false;
		spend(Actor::TICK);
		return true;
	}

	return Mob::act();
}

// Java: private boolean selfTeleport( int cell ) (:142-153)
//   if (Actor.findChar(cell) == null && Dungeon.level.openSpace[cell]) {
//       PinCushion pin = buff(PinCushion.class);
//       if (pin != null) pin.detach();
//       ScrollOfTeleportation.appear(this, cell);
//       selfTeleCooldown = 100;
//       return true;
//   }
//   return false;
bool Golem::selfTeleport(int cell) {
	// Java's && short-circuits: an occupied cell never reads openSpace.
	if (Actor::findChar(cell) != nullptr) {
		return false;
	}

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Golem::selfTeleport(): Dungeon.level is null (Golem.java:143)");
	}
	levels::Level& level = *Dungeon::level;

	// Java indexes openSpace unchecked and throws AIOOBE at the edge.
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Golem::selfTeleport(): cell %d is outside the level "
			"(Golem.java:143)",
			cell);
	}
	if (!level.openSpace[static_cast<size_t>(cell)]) {
		return false;
	}

	// Java: PinCushion pin = buff(PinCushion.class);
	//       if (pin != null) pin.detach();
	// PinCushion is unported; the dotted-name query is the -fno-rtti class
	// test and detach() is Buff's virtual (a test double can stand in).
	const spd::Ref<buffs::Buff> pin = buff(kPinCushion);
	if (pin != nullptr) {
		pin->detach();
	}

	appear(*this, cell);
	selfTeleCooldown = 100;
	return true;
}

// Java: public void onZapComplete() (:155-158)
//   teleportEnemy();
//   next();
void Golem::onZapComplete() {
	teleportEnemy();
	next();
}

// Java: public void teleportEnemy() (:160-187)
//   spend(TICK);
//   int bestPos = enemy.pos;
//   for (int i : PathFinder.NEIGHBOURS8){
//       if (Dungeon.level.passable[pos + i]
//           && Actor.findChar(pos+i) == null
//           && (Dungeon.level.openSpace[pos+i] || !Char.hasProp(enemy, Property.LARGE))
//           && Dungeon.level.trueDistance(pos+i, enemy.pos)
//                  > Dungeon.level.trueDistance(bestPos, enemy.pos)){
//           bestPos = pos+i;
//       }
//   }
//   if (enemy.buff(MagicImmune.class) != null) bestPos = enemy.pos;
//   if (bestPos != enemy.pos){
//       ScrollOfTeleportation.appear(enemy, bestPos);
//       if (enemy instanceof Hero){
//           ((Hero) enemy).interrupt();
//           Dungeon.observe();
//           GameScene.updateFog();
//       }
//   }
//   enemyTeleCooldown = 20;
void Golem::teleportEnemy() {
	spend(Actor::TICK);

	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Golem::teleportEnemy(): enemy is null (Golem.java:163)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Golem::teleportEnemy(): Dungeon.level is null (Golem.java:165)");
	}
	levels::Level& level = *Dungeon::level;

	int bestPos = enemy->pos;
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int n = pos + i;
		// Java indexes the level arrays unchecked and throws AIOOBE at the
		// map edge. The port follows PathFinder.h's documented policy and
		// treats an out-of-range neighbour as "no such cell".
		if (n < 0 || n >= level.length()) {
			continue;
		}
		if (level.passable[static_cast<size_t>(n)] &&
		    Actor::findChar(n) == nullptr &&
		    (level.openSpace[static_cast<size_t>(n)] ||
		     !Char::hasProp(enemy, Char::Property::LARGE)) &&
		    level.trueDistance(n, enemy->pos) >
		        level.trueDistance(bestPos, enemy->pos)) {
			bestPos = n;
		}
	}

	// Java: if (enemy.buff(MagicImmune.class) != null) bestPos = enemy.pos;
	if (enemy->buff(kMagicImmune) != nullptr) {
		bestPos = enemy->pos;
	}

	if (bestPos != enemy->pos) {
		appear(*enemy, bestPos);

		hero::Hero* const asHeroChar = enemy->asHero();
		if (asHeroChar != nullptr) {
			asHeroChar->interrupt();
			// Java: Dungeon.observe(); GameScene.updateFog(); (:181-182)
			// Dungeon::observe is only a loud stub and GameScene is unported
			// (updateFog is rendering). interrupt() above is the ported part.
			unportedMethod("Golem::teleportEnemy()",
			               "Dungeon::observe and GameScene::updateFog "
			               "(Golem.java:181-182)");
		}
	}

	enemyTeleCooldown = 20;
}

// Java: private boolean canTele(int target) (:189-197)
//   if (enemyTeleCooldown > 0) return false;
//   PathFinder.buildDistanceMap(target, BArray.not(Dungeon.level.solid, null),
//                               Dungeon.level.distance(pos, target)+1);
//   //zaps can go around blocking terrain, but not through it
//   if (PathFinder.distance[pos] == Integer.MAX_VALUE) return false;
//   return true;
bool Golem::canTele(int target) {
	if (enemyTeleCooldown > 0) return false;

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Golem::canTele(): Dungeon.level is null (Golem.java:191)");
	}
	levels::Level& level = *Dungeon::level;

	PathFinder::buildDistanceMap(target, BArray::not_(level.solid),
	                             level.distance(pos, target) + 1);

	// Java indexes distance[pos] unchecked. PathFinder.h's documented policy
	// reads an out-of-range cell as "no such cell", i.e. unreachable.
	const size_t at = static_cast<size_t>(pos);
	if (at >= PathFinder::distance.size()) return false;
	return PathFinder::distance[at] != INT_MAX;
}

// ---------------------------------------------------------------------------
// Golem$Wandering (:199-220)
// ---------------------------------------------------------------------------

Golem::Wandering::Wandering(Golem& g) : Mob::Wandering(g), golem_(g) {}

// Java: @Override protected boolean continueWandering() (:202-219)
//   enemySeen = false;
//   int oldPos = pos;
//   if (target != -1 && getCloser( target )) {
//       spend( 1 / speed() );
//       return moveSprite( oldPos, pos );
//   } else if (!Dungeon.bossLevel() && target != -1 && target != pos
//              && selfTeleCooldown <= 0) {
//       ((GolemSprite)sprite).teleParticles(true);
//       teleporting = true;
//       spend( 2*TICK );
//   } else {
//       target = randomDestination();
//       spend( TICK );
//   }
//   return true;
bool Golem::Wandering::continueWandering() {
	golem_.enemySeen = false;

	const int oldPos = golem_.pos;
	if (golem_.target != -1 && golem_.getCloser(golem_.target)) {
		golem_.spend(1.0f / golem_.speed());
		return golem_.moveSprite(oldPos, golem_.pos);
	} else if (!Dungeon::bossLevel() && golem_.target != -1 &&
	           golem_.target != golem_.pos && golem_.selfTeleCooldown <= 0) {
		// Java: ((GolemSprite)sprite).teleParticles(true); -- VFX only.
		if (static_cast<Char&>(golem_).sprite != nullptr) {
			unportedMethod("Golem::Wandering::continueWandering()",
			               "GolemSprite::teleParticles(true) "
			               "(Golem.java:210)");
		}
		golem_.teleporting = true;
		golem_.spend(2 * Actor::TICK);
	} else {
		golem_.target = randomDestination();
		golem_.spend(Actor::TICK);
	}
	return true;
}

// Java: @Override public boolean act(boolean enemyInFOV, boolean justAlerted)
// (:201-219) -- inherited from Mob.Wandering, whose Java body is
//   if (enemyInFOV && (justAlerted || Random.Float() < detectionChance(enemy)))
//       return noticeEnemy();
//   return continueWandering();
// Reimplemented here because Mob.h's continueWandering() is non-virtual (see
// Golem.h): calling Mob::Wandering::act would run the BASE continueWandering
// and never the Golem branch above.
bool Golem::Wandering::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV && !justAlerted && golem_.enemy == nullptr) {
		// Mob.Wandering.detectionChance dereferences enemy; Java NPEs.
		spd::throwJavaException(
			"NullPointerException",
			"Golem::Wandering::act(): enemyInFOV with a null enemy "
			"(Mob.java:1304)");
	}
	if (enemyInFOV &&
	    (justAlerted || Random::Float() < detectionChance(golem_.enemy))) {
		return noticeEnemy();
	}
	return continueWandering();
}

// ---------------------------------------------------------------------------
// Golem$Hunting (:222-286)
// ---------------------------------------------------------------------------

Golem::Hunting::Hunting(Golem& g) : Mob::Hunting(g), golem_(g) {}

// Java: @Override public boolean act(boolean enemyInFOV, boolean justAlerted)
// (:225-268)
bool Golem::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (!enemyInFOV || golem_.canAttack(golem_.enemy)) {
		return Mob::Hunting::act(enemyInFOV, justAlerted);
	}

	if (handleRecentAttackers()) {
		return act(true, justAlerted);
	}

	golem_.enemySeen = true;
	if (golem_.enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Golem::Hunting::act(): enemy is null (Golem.java:235)");
	}
	golem_.target = golem_.enemy->pos;

	const int oldPos = golem_.pos;

	// Java: if (distance(enemy) >= 1 && Random.Int(100/distance(enemy)) == 0
	//           && !Char.hasProp(enemy, Property.IMMOVABLE) && canTele(target))
	const int dist = golem_.distance(*golem_.enemy);
	if (dist >= 1 && Random::Int(100 / dist) == 0 &&
	    !Char::hasProp(golem_.enemy, Char::Property::IMMOVABLE) &&
	    golem_.canTele(golem_.target)) {
		// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible))
		//           { sprite.zap( enemy.pos ); return false; }
		//       else { teleportEnemy(); return true; }
		// The headless sprite is null, so Java takes the else branch exactly.
		// A real sprite would need CharSprite::zap/visible.
		if (static_cast<Char&>(golem_).sprite != nullptr) {
			unportedMethod("Golem::Hunting::act()",
			               "CharSprite::zap/visible (Golem.java:241-243)");
		}
		golem_.teleportEnemy();
		return true;
	} else if (golem_.getCloser(golem_.target)) {
		golem_.spend(1.0f / golem_.speed());
		return golem_.moveSprite(oldPos, golem_.pos);
	} else if (!Char::hasProp(golem_.enemy, Char::Property::IMMOVABLE) &&
	           golem_.canTele(golem_.target)) {
		if (static_cast<Char&>(golem_).sprite != nullptr) {
			unportedMethod("Golem::Hunting::act()",
			               "CharSprite::zap/visible (Golem.java:254-256)");
		}
		golem_.teleportEnemy();
		return true;
	} else {
		// attempt to swap targets if the current one can't be reached or
		// teleported
		return handleUnreachableTarget(enemyInFOV, justAlerted);
	}
}

// Java: @Override protected boolean handleUnreachableTarget(
//     boolean enemyInFOV, boolean justAlerted) (:271-285)
//   boolean result = super.handleUnreachableTarget(enemyInFOV, justAlerted);
//   //try to self-teleport in these cases, unless we're in stealth gameplay
//   //(no random TP there)
//   if (state == WANDERING && !(state instanceof Mob.StealthGameplayWandering)){
//       target = Dungeon.level.randomDestination( Golem.this );
//       if (!Dungeon.bossLevel() && target != -1 && target != pos
//               && selfTeleCooldown <= 0) {
//           ((GolemSprite)sprite).teleParticles(true);
//           teleporting = true;
//           spend( TICK ); //already spent a turn swapping states, so just 1
//       }
//   }
//   return result;
bool Golem::Hunting::handleUnreachableTarget(bool enemyInFOV,
                                             bool justAlerted) {
	const bool result =
		Mob::Hunting::handleUnreachableTarget(enemyInFOV, justAlerted);

	// Java: state == WANDERING -- Ref identity, exactly like Java's ==.
	if (golem_.state == golem_.WANDERING) {
		// Java: !(state instanceof Mob.StealthGameplayWandering).
		// -fno-rtti cannot ask the question and the frozen Mob.h exposes no
		// marker for the stealth subclass, so the check is omitted. The
		// stealth Wandering is only installed by activateSteathGameplay-
		// Behaviour(), called from the unported dwarven-vault content, so
		// every reachable state here is the plain Wandering. Revisit when
		// the vault content lands.

		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Golem::Hunting::handleUnreachableTarget(): Dungeon.level is "
				"null (Golem.java:276)");
		}
		golem_.target = Dungeon::level->randomDestination(&golem_);

		if (!Dungeon::bossLevel() && golem_.target != -1 &&
		    golem_.target != golem_.pos && golem_.selfTeleCooldown <= 0) {
			// Java: ((GolemSprite)sprite).teleParticles(true); -- VFX only.
			if (static_cast<Char&>(golem_).sprite != nullptr) {
				unportedMethod(
					"Golem::Hunting::handleUnreachableTarget()",
					"GolemSprite::teleParticles(true) (Golem.java:278)");
			}
			golem_.teleporting = true;
			// Already spent a turn swapping states, so just one more here.
			golem_.spend(Actor::TICK);
		}
	}

	return result;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
