// SPD-MCU -- port of ...actors.mobs.RipperDemon. See RipperDemon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RipperDemon.h"

#include <cmath>
#include <cstddef>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RipperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon";

// Java: Buff.affect(leapVictim, Bleeding.class) -- named only as a string and
// a template argument here.
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

// Java: private static final String LAST_ENEMY_POS = "last_enemy_pos";
// LEAP_POS = "leap_pos"; LEAP_CD = "leap_cd"; (:90-92)
const char* const LAST_ENEMY_POS = "last_enemy_pos";
const char* const LEAP_POS = "leap_pos";
const char* const LEAP_CD = "leap_cd";

// Bleeding is referenced only through its dotted name and the affect<>
// template, so this TU would otherwise reference no out-of-line Bleeding
// symbol. A static library then drops Bleeding.cpp.obj and its
// SPD_REGISTER_CLASS initializer never runs, which is exactly the
// ClassNotFoundException the registry lookup throws. This never-called thunk
// supplies the missing reference: constructing a Bleeding names
// Bleeding::Bleeding(). The volatile read in Hunting::act stops the optimiser
// from discarding it -- [[maybe_unused]] alone, or even `(void)kLinkBleeding`,
// is dropped at -O2 (GrippingTrap.cpp's kLinkCripple, verified with clang -O2).
spd::Ref<buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<buffs::Bleeding>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon",
	RipperDemon);

// Dungeon.level for the direct dereferences. Java throws NullPointerException;
// the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
bool flagAt(const watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Shaman/Warlock convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"RipperDemon: %s has no shared owner, so Buff::affect cannot "
			"take a Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// Java's anonymous Callback passed to sprite.jump (RipperDemon.java:190-215).
// Java captures the enclosing Hunting instance plus the effectively-final
// leapVictim/endPos; a C++ callback outlives the call, so it stores the
// RipperDemon reference and copies instead of stack references.
class RipperLeapCallback : public watabou::utils::Callback {
public:
	RipperLeapCallback(RipperDemon& ripper, Char* leapVictim, int32_t endPos)
		: ripper_(ripper), leapVictim_(leapVictim), endPos_(endPos) {}

	void call() override {
		if (leapVictim_ != nullptr &&
		    ripper_.alignment != leapVictim_->alignment) {
			if (Char::hit(&ripper_, leapVictim_,
			              static_cast<float>(Char::INFINITE_ACCURACY), false)) {
				// Java: Buff.affect(leapVictim, Bleeding.class)
				//           .set(0.75f * damageRoll()); (:196)
				// The affect() call attaches first, then damageRoll() draws,
				// then set() draws -- Java's left-to-right order.
				const spd::Ref<buffs::Bleeding> bleeding =
					buffs::Buff::affect<buffs::Bleeding>(refOf(leapVictim_),
					                                    kBleeding);
				bleeding->set(0.75f *
				              static_cast<float>(ripper_.damageRoll()));
				// Linker anchor, not a call: see kLinkBleeding.
				(void)kLinkBleeding;
				// Java: leapVictim.sprite.flash(); (:197). The HIT sound is
				// audio only and is skipped.
				if (leapVictim_->sprite != nullptr) {
					leapVictim_->sprite->flash();
				}
			} else {
				// Java: leapVictim.sprite.showStatus(CharSprite.NEUTRAL,
				//           leapVictim.defenseVerb()); (:200). The MISS sound
				// is audio only and is skipped.
				if (leapVictim_->sprite != nullptr) {
					leapVictim_->sprite->showStatus(
						sprites::CharSprite::NEUTRAL,
						leapVictim_->defenseVerb());
				}
			}
		}

		// Java: if (endPos != leapPos) Actor.add(new Pushing(this,
		//       leapPos, endPos)); (:205-207)
		// Pushing is a visual-only actor (it moves the sprite, never the
		// Char); with the null sprite its own act() does nothing.

		ripper_.pos = endPos_;
		ripper_.leapPos = -1;
		// Java: sprite.idle(); (:211)
		if (static_cast<Char&>(ripper_).sprite != nullptr) {
			static_cast<Char&>(ripper_).sprite->idle();
		}
		levelOrThrow("RipperDemon::Hunting::act()").occupyCell(ripper_);
		ripper_.next();
	}

private:
	RipperDemon& ripper_;
	Char* leapVictim_;
	int32_t endPos_;
};

}  // namespace

// Java's instance initializer (:47-63).
RipperDemon::RipperDemon() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.RipperSprite";

	HP = HT = 60;
	defenseSkill_ = 22;
	// Java: viewDistance = Light.DISTANCE; (:52) -- Light.h is delivered
	// alongside this class by Wave 22A; DISTANCE is 6.
	viewDistance = buffs::Light::DISTANCE;

	EXP = 9;  // for corrupting
	maxLvl = -2;

	// Java: HUNTING = new Hunting(); -- replaces Mob's own Hunting instance.
	HUNTING = spd::makeRef<Hunting>(*this);

	baseSpeed = 1.0f;

	properties_.add(Char::Property::DEMONIC);
	properties_.add(Char::Property::UNDEAD);
}

const char* RipperDemon::javaClassName() const {
	return kName;
}

// Java: return 0; (:66)
float RipperDemon::spawningWeight() {
	return 0.0f;
}

// Java: return Random.NormalIntRange( 15, 25 ); (:72)
int32_t RipperDemon::damageRoll() {
	return Random::NormalIntRange(15, 25);
}

// Java: return 30; (:77)
int32_t RipperDemon::attackSkill(Char* target) {
	(void)target;
	return 30;
}

// Java: return super.attackDelay()*0.5f; (:82)
float RipperDemon::attackDelay() {
	return Mob::attackDelay() * 0.5f;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 4); (:87)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. Mob does
// not override drRoll(), so super.drRoll() is Char's.
int32_t RipperDemon::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 4);
}

// Java: storeInBundle (:94-100).
void RipperDemon::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(LAST_ENEMY_POS, lastEnemyPos);
	bundle.putInt(LEAP_POS, leapPos);
	bundle.putFloat(LEAP_CD, leapCooldown);
}

// Java: restoreFromBundle (:102-108).
// Java's JSONObject.get* throws when a key is missing; the port's Bundle
// getters follow org.json's opt-style fallback (compat/Bundle.cpp). Since
// storeInBundle always writes every key, a save written by the game
// round-trips exactly; only a hand-built bundle differs.
void RipperDemon::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	lastEnemyPos = bundle.getInt(LAST_ENEMY_POS);
	leapPos = bundle.getInt(LEAP_POS);
	leapCooldown = bundle.getFloat(LEAP_CD);
}

// Java: @Override protected boolean act() (:112-132)
bool RipperDemon::act() {
	if (state == WANDERING) {
		leapPos = -1;
	}

	const spd::Ref<AiState> lastState = state;
	const bool result = Mob::act();
	if (paralysed <= 0) leapCooldown -= 1.0f;

	// if state changed from wandering to hunting, we haven't acted yet, don't
	// update.
	if (!(lastState == WANDERING && state == HUNTING)) {
		if (enemy != nullptr) {
			lastEnemyPos = enemy->pos;
		} else {
			// Java: lastEnemyPos = Dungeon.hero.pos;
			Char* const hero = Dungeon::heroChar();
			if (hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"RipperDemon::act(): Dungeon.hero is null "
					"(RipperDemon.java:127)");
			}
			lastEnemyPos = hero->pos;
		}
	}

	return result;
}

// Java: public boolean act( boolean enemyInFOV, boolean justAlerted )
// (:141-297), the whole Hunting state.
//
// The leap animation is CharSprite/RipperSprite work: with a real sprite the
// jump callback is deferred to the animation, with the headless null sprite it
// runs immediately (the callback's only delayed part is next(), which is safe
// to call synchronously).
bool RipperDemon::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (ripper_.leapPos != -1) {
		// Java: leapCooldown = Random.NormalIntRange(2, 4); (:145)
		ripper_.leapCooldown =
			static_cast<float>(Random::NormalIntRange(2, 4));

		if (ripper_.rooted) {
			ripper_.leapPos = -1;
			return true;
		}

		// Java: Ballistica b = new Ballistica(pos, leapPos,
		//     Ballistica.STOP_TARGET | Ballistica.STOP_SOLID);
		// leapPos = b.collisionPos; (:152-153)
		// Named leapPath, not `path`: `path` is Char's protected member.
		mechanics::Ballistica leapPath(
			ripper_.pos, ripper_.leapPos,
			mechanics::Ballistica::STOP_TARGET |
				mechanics::Ballistica::STOP_SOLID);
		if (!leapPath.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"RipperDemon::Hunting::act(): Ballistica.collisionPos is null "
				"(RipperDemon.java:153 unboxes it)");
		}
		ripper_.leapPos = *leapPath.collisionPos;

		// Java: final Char leapVictim = Actor.findChar(leapPos);
		//       final int endPos; (:155-156)
		Char* const leapVictim = Actor::findChar(ripper_.leapPos);
		// Both Java branches assign endPos before it is read; the
		// initializer only silences -Wmaybe-uninitialized.
		int32_t endPos = ripper_.leapPos;
		// Hoisted out of the leapVictim block below: Java dereferences
		// Dungeon.level in the sprite.visible line (:189) as well.
		levels::Level& level = levelOrThrow("RipperDemon::Hunting::act()");

		// ensure there is somewhere to land after leaping
		if (leapVictim != nullptr) {
			int32_t bouncepos = -1;

			// attempt to bounce in free passable space
			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				const int32_t cell = ripper_.leapPos + i;
				if ((bouncepos == -1 ||
				     level.trueDistance(ripper_.pos, cell) <
				         level.trueDistance(ripper_.pos, bouncepos)) &&
				    Actor::findChar(cell) == nullptr &&
				    flagAt(level.passable, cell,
				           "RipperDemon::Hunting::act(): passable")) {
					bouncepos = cell;
				}
			}
			// try again, allowing a bounce into any non-solid terrain
			if (bouncepos == -1) {
				for (const int32_t i : PathFinder::NEIGHBOURS8) {
					const int32_t cell = ripper_.leapPos + i;
					if ((bouncepos == -1 ||
					     level.trueDistance(ripper_.pos, cell) <
					         level.trueDistance(ripper_.pos, bouncepos)) &&
					    Actor::findChar(cell) == nullptr &&
					    !flagAt(level.solid, cell,
					            "RipperDemon::Hunting::act(): solid")) {
						bouncepos = cell;
					}
				}
			}
			// if no valid position, cancel the leap
			if (bouncepos == -1) {
				ripper_.leapPos = -1;
				return true;
			} else {
				endPos = bouncepos;
			}
		}

		// Java (:189): sprite.visible = Dungeon.level.heroFOV[pos] ||
		// heroFOV[leapPos] || heroFOV[endPos];
		if (static_cast<Char&>(ripper_).sprite != nullptr) {
			static_cast<Char&>(ripper_).sprite->visible =
				flagAt(level.heroFOV, ripper_.pos,
				       "RipperDemon::Hunting::act(): heroFOV") ||
				flagAt(level.heroFOV, ripper_.leapPos,
				       "RipperDemon::Hunting::act(): heroFOV") ||
				flagAt(level.heroFOV, endPos,
				       "RipperDemon::Hunting::act(): heroFOV");
		}

		// Java (:190): sprite.jump(pos, leapPos, callback); -- the deferred
		// animation. The callback runs when the jump completes; with the
		// headless null sprite no animation exists, so it runs immediately
		// (its only delayed part is next(), which is safe synchronously).
		const spd::Ref<watabou::utils::Callback> leapCallback =
			spd::makeRef<RipperLeapCallback>(ripper_, leapVictim, endPos);
		if (static_cast<Char&>(ripper_).sprite != nullptr) {
			// RipperSprite::jump SHADOWS CharSprite::jump (non-virtual in the
			// port), so reproduce the 3-arg form's height/duration and call
			// the shadow directly, keeping Java's leap animation.
			float distance =
				level.trueDistance(ripper_.pos, ripper_.leapPos);
			if (distance < 1.0f) distance = 1.0f;
			static_cast<sprites::RipperSprite*>(
				static_cast<Char&>(ripper_).sprite)
				->jump(ripper_.pos, ripper_.leapPos, distance * 2.0f,
				       distance * 0.1f, leapCallback);
		} else {
			leapCallback->call();
		}
		return false;
	}

	ripper_.enemySeen = enemyInFOV;

	// Java (:219-225) is exactly Mob.Hunting's first branch, including
	// `recentlyAttackedBy.clear();` -- private in the frozen Mob.h, so the
	// base act() runs it (it returns inside that branch).
	if (enemyInFOV) {
		if (ripper_.enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RipperDemon::Hunting::act(): enemy is null "
				"(RipperDemon.java:220)");
		}
		if (!ripper_.isCharmedBy(*ripper_.enemy) &&
		    ripper_.canAttack(ripper_.enemy)) {
			return Mob::Hunting::act(enemyInFOV, justAlerted);
		}
	}

	// if we cannot attack our target, but were hit by something else that
	// is visible and attackable or closer, swap targets
	if (handleRecentAttackers()) {
		return act(true, justAlerted);
	}

	if (enemyInFOV) {
		ripper_.target = ripper_.enemy->pos;
	} else if (ripper_.enemy == nullptr) {
		// Java: sprite.showLost(); (:237)
		if (static_cast<Char&>(ripper_).sprite != nullptr) {
			static_cast<Char&>(ripper_).sprite->showLost();
		}
		ripper_.state = ripper_.WANDERING;
		ripper_.target = static_cast<Mob::Wandering&>(*ripper_.WANDERING)
		                     .randomDestination();
		ripper_.spend(Actor::TICK);
		return true;
	}

	if (ripper_.leapCooldown <= 0.0f && enemyInFOV && !ripper_.rooted) {
		levels::Level& level =
			levelOrThrow("RipperDemon::Hunting::act()");
		if (level.distance(ripper_.pos, ripper_.enemy->pos) >= 3) {
			int32_t targetPos = ripper_.enemy->pos;
			if (ripper_.lastEnemyPos != ripper_.enemy->pos) {
				int32_t closestIdx = 0;
				for (int32_t i = 1;
				     i < static_cast<int32_t>(PathFinder::CIRCLE8.size());
				     i++) {
					const int32_t candidate =
						ripper_.enemy->pos +
						PathFinder::CIRCLE8[static_cast<std::size_t>(i)];
					const int32_t closest =
						ripper_.enemy->pos +
						PathFinder::CIRCLE8[static_cast<std::size_t>(
							closestIdx)];
					if (level.trueDistance(ripper_.lastEnemyPos,
					                       candidate) <
					    level.trueDistance(ripper_.lastEnemyPos,
					                       closest)) {
						closestIdx = i;
					}
				}
				targetPos =
					ripper_.enemy->pos +
					PathFinder::CIRCLE8[static_cast<std::size_t>(
						(closestIdx + 4) % 8)];
			}

			mechanics::Ballistica aim(
				ripper_.pos, targetPos,
				mechanics::Ballistica::STOP_TARGET |
					mechanics::Ballistica::STOP_SOLID);
			if (!aim.collisionPos.has_value()) {
				spd::throwJavaException(
					"NullPointerException",
					"RipperDemon::Hunting::act(): Ballistica.collisionPos is "
					"null (RipperDemon.java:261 unboxes it)");
			}
			// try aiming directly at hero if aiming near them doesn't work
			if (*aim.collisionPos != targetPos &&
			    targetPos != ripper_.enemy->pos) {
				targetPos = ripper_.enemy->pos;
				aim = mechanics::Ballistica(
					ripper_.pos, targetPos,
					mechanics::Ballistica::STOP_TARGET |
						mechanics::Ballistica::STOP_SOLID);
				if (!aim.collisionPos.has_value()) {
					spd::throwJavaException(
						"NullPointerException",
						"RipperDemon::Hunting::act(): Ballistica.collisionPos "
						"is null (RipperDemon.java:263 unboxes it)");
				}
			}
			if (*aim.collisionPos == targetPos) {
				// get ready to leap
				ripper_.leapPos = targetPos;
				// don't want to overly punish players with slow move or
				// attack speed
				const float attackDelay = ripper_.attackDelay();
				const float delay = GameMath::gate(
					attackDelay,
					static_cast<float>(static_cast<int32_t>(std::ceil(
						static_cast<double>(
							ripper_.enemy->cooldown())))),
					3.0f * attackDelay);
				ripper_.spend(delay);

				// Java (:271-276):
				//   if (heroFOV[pos] || heroFOV[leapPos]){
				//       GLog.w(Messages.get(this, "leap"));
				//       GameScene.targetedCell(leapPos, delay);
				//       ((RipperSprite)sprite).leapPrep(leapPos);
				//       Dungeon.hero.interrupt();
				//   }
				if (flagAt(level.heroFOV, ripper_.pos,
				           "RipperDemon::Hunting::act(): heroFOV") ||
				    flagAt(level.heroFOV, ripper_.leapPos,
				           "RipperDemon::Hunting::act(): heroFOV")) {
					utils::GLog::w(messages::Messages::get(
						ripper_.messageClass(), "leap"));
					scenes::GameScene::targetedCell(ripper_.leapPos, delay);
					if (static_cast<Char&>(ripper_).sprite != nullptr) {
						static_cast<sprites::RipperSprite*>(
							static_cast<Char&>(ripper_).sprite)
							->leapPrep(ripper_.leapPos);
					}
					if (!Dungeon::hero) {
						spd::throwJavaException(
							"NullPointerException",
							"RipperDemon::Hunting::act(): Dungeon.hero is "
							"null (RipperDemon.java:275)");
					}
					Dungeon::hero->interrupt();
				}
				return true;
			}
		}
	}

	const int32_t oldPos = ripper_.pos;
	if (ripper_.target != -1 && ripper_.getCloser(ripper_.target)) {
		ripper_.spend(1.0f / ripper_.speed());
		return ripper_.moveSprite(oldPos, ripper_.pos);
	} else {
		ripper_.spend(Actor::TICK);
		if (!enemyInFOV) {
			// Java: sprite.showLost(); (:290)
			if (static_cast<Char&>(ripper_).sprite != nullptr) {
				static_cast<Char&>(ripper_).sprite->showLost();
			}
			ripper_.state = ripper_.WANDERING;
			ripper_.target =
				levelOrThrow("RipperDemon::Hunting::act()")
					.randomDestination(&ripper_);
		}
		return true;
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
