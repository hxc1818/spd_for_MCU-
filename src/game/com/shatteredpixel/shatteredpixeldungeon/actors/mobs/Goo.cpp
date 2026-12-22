// SPD-MCU -- port of ...actors.mobs.Goo. See Goo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"

#include <cmath>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/WornKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/GooBlob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GooSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo";

// The buffs Goo's bodies name.
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Java: private final String PUMPEDUP = "pumpedup"; (:326)
//        private final String HEALINC = "healinc"; (:327)
const char* const PUMPEDUP = "pumpedup";
const char* const HEALINC = "healinc";

// Ooze is named here only as a string (Buff::affect takes the dotted name)
// and through the compile-time Ooze::DURATION, so this TU would otherwise
// reference no out-of-line Ooze symbol. A static library then drops
// Ooze.cpp.obj and its SPD_REGISTER_CLASS initializer never runs, which is
// exactly the ClassNotFoundException the registry lookup throws. This
// never-called thunk supplies the missing reference: constructing an Ooze
// names Ooze::Ooze(). The volatile read in attackProc() stops the optimiser
// from discarding it -- [[maybe_unused]] alone, or even `(void)kLinkOoze`, is
// dropped at -O2 (Acidic.cpp's kLinkOoze, verified with clang -O2).
spd::Ref<buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<buffs::Ooze>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo", Goo);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for direct dereferences. Java NPEs when it is null; the port
// refuses loudly instead of touching a null Ref (the Mob.cpp policy, but this
// helper is file-local: Mob::requireLevel is private and hidden here).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] fields directly, which AIOOBEs on a stale array. The
// port refuses loudly (Mob::fovAt's policy; not named fovAt because
// Mob::fovAt(int) is private and would hide it).
bool heroFovAt(const levels::Level& level, int pos, const char* method) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: pos %d outside heroFOV (%d cells)", method, pos,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(pos)] != 0;
}

// Java indexes boolean[] fields directly, which AIOOBEs on a stale array;
// the port refuses loudly with the Java exception name (DM300.cpp's policy).
bool passableAt(const levels::Level& level, int32_t cell, const char* method) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.passable.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside passable (%d cells)", method, cell,
			static_cast<int>(level.passable.size()));
	}
	return level.passable[static_cast<size_t>(cell)] != 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory in Buff.h refuses it with a
// NullPointerException, exactly where Java NPE'd); a char without a shared
// owner cannot yield a Ref (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Warlock.cpp convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Goo::attackProc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char> (Goo.java:158)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// The exact-class LockedFloor query is guaranteed by Char::buff(name): the
// stored buff's javaClassName() is this literal. The cast is the port's
// -fno-rtti stand-in for Java's (LockedFloor) check at the same site
// (BrokenSeal.cpp / HolyTome.cpp precedent).
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

}  // namespace

// Java's instance initializer (:53-62).
Goo::Goo() {
	HP = HT =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 120 : 100;
	EXP = 10;
	defenseSkill_ = 8;
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GooSprite";

	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::DEMONIC);
	properties_.add(Char::Property::ACIDIC);
}

const char* Goo::javaClassName() const {
	return kName;
}

// Java: @Override public int damageRoll() (:68-81)
//   int min = 1;
//   int max = (HP*2 <= HT) ? 12 : 8;
//   if (pumpedUp > 0) {
//       pumpedUp = 0;
//       if (enemy == Dungeon.hero) {
//           Statistics.qualifiedForBossChallengeBadge = false;
//           Statistics.bossScores[0] -= 100;
//       }
//       return Random.NormalIntRange( min*3, max*3 );
//   } else {
//       return Random.NormalIntRange( min, max );
//   }
int32_t Goo::damageRoll() {
	const int32_t min = 1;
	const int32_t max = (HP * 2 <= HT) ? 12 : 8;
	if (pumpedUp > 0) {
		pumpedUp = 0;
		if (enemy == Dungeon::heroChar()) {
			Statistics::qualifiedForBossChallengeBadge = false;
			// Java indexes int[5] unchecked.
			if (Statistics::bossScores.empty()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Goo::damageRoll: bossScores length %d",
					static_cast<int>(Statistics::bossScores.size()));
			}
			Statistics::bossScores[0] -= 100;
		}
		return Random::NormalIntRange(min * 3, max * 3);
	}
	return Random::NormalIntRange(min, max);
}

// Java: @Override public int attackSkill( Char target ) (:84-89)
int32_t Goo::attackSkill(Char* target) {
	(void)target;
	int32_t attack = 10;
	if (HP * 2 <= HT) attack = 15;
	if (pumpedUp > 0) attack *= 2;
	return attack;
}

// Java: @Override public int defenseSkill(Char enemy) (:92-94)
//   return (int)(super.defenseSkill(enemy) * ((HP*2 <= HT)? 1.5 : 1));
int32_t Goo::defenseSkill(Char* enemy) {
	const int32_t base = Mob::defenseSkill(enemy);
	if (HP * 2 <= HT) {
		return static_cast<int32_t>(static_cast<float>(base) * 1.5f);
	}
	return base;
}

// Java: @Override public int drRoll() (:97-99)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super.drRoll() is Char's.
int32_t Goo::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 2);
}

// Java: @Override public boolean act() (:102-139)
bool Goo::act() {
	// Java: if (state != HUNTING && pumpedUp > 0){ pumpedUp = 0;
	//           sprite.idle(); }
	if (state != HUNTING && pumpedUp > 0) {
		pumpedUp = 0;
		// Java: sprite.idle(); (Goo.java:106) -- inherited CharSprite::idle.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->idle();
		}
	}

	levels::Level& level = levelOrThrow("Goo::act()");
	if (!flying && level.water[static_cast<size_t>(pos)] && HP < HT) {
		HP += healInc;
		Statistics::qualifiedForBossChallengeBadge = false;

		// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
		// A hero-owned buff query: with no hero Java has nothing to query
		// (the Mob.h policy -- a query that only gates a hero-owned effect
		// takes Java's "hero has nothing" value).
		if (Char* const hero = Dungeon::heroChar()) {
			if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->removeTime(
						static_cast<float>(healInc));
				} else {
					asLockedFloor(lock)->removeTime(
						static_cast<float>(healInc) * 1.5f);
				}
			}
		}

		// Java: if (Dungeon.level.heroFOV[pos])
		//           sprite.showStatusWithIcon(POSITIVE, healInc, HEALING);
		// The status line is sprite-only VFX; the FOV read itself is real.
		if (heroFovAt(level, pos, "Goo::act()")) {
			if (static_cast<Char&>(*this).sprite != nullptr) {
				// Java: sprite.showStatusWithIcon( CharSprite.POSITIVE,
				//     Integer.toString(healInc), FloatingText.HEALING );
				static_cast<Char&>(*this).sprite->showStatusWithIcon(
					sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(healInc)),
					effects::FloatingText::HEALING);
			}
		}

		if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES) &&
		    healInc < 3) {
			healInc++;
		}
		if (HP * 2 > HT) {
			// Java: BossHealthBar.bleed(false);
			//       ((GooSprite)sprite).spray(false);
			//       HP = Math.min(HP, HT);
			ui::BossHealthBar::bleed(false);
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<sprites::GooSprite*>(
					static_cast<Char&>(*this).sprite)->spray(false);
			}
			HP = spd::Math::min(HP, HT);
		}
	} else {
		healInc = 1;
	}

	// Java: if (state != SLEEPING){ Dungeon.level.seal(); }
	if (state != SLEEPING) {
		level.seal();
	}

	return Mob::act();
}

// Java: @Override protected boolean canAttack( Char enemy ) (:142-152)
bool Goo::canAttack(Char* enemy) {
	if (pumpedUp > 0) {
		if (enemy == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "Goo::canAttack(): enemy is null");
		}
		levels::Level& level = levelOrThrow("Goo::canAttack()");
		// we check both from and to in this case as projectile logic isn't
		// always symmetrical. this helps trim out BS edge-cases
		if (level.distance(enemy->pos, pos) > 2) {
			return false;
		}
		constexpr int32_t params = mechanics::Ballistica::STOP_TARGET |
		                           mechanics::Ballistica::STOP_SOLID |
		                           mechanics::Ballistica::IGNORE_SOFT_SOLID;
		mechanics::Ballistica to(pos, enemy->pos, params);
		// Java unboxes the nullable Integer; the constructor always assigns
		// one, so an empty optional is a port invariant violation.
		if (!to.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"Goo::canAttack(): Ballistica.collisionPos is null "
				"(Goo.java:147 unboxes it)");
		}
		if (*to.collisionPos != enemy->pos) {
			return false;
		}
		mechanics::Ballistica from(enemy->pos, pos, params);
		if (!from.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"Goo::canAttack(): Ballistica.collisionPos is null "
				"(Goo.java:148 unboxes it)");
		}
		return *from.collisionPos == pos;
	}
	return Mob::canAttack(enemy);
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:155-167)
//   damage = super.attackProc( enemy, damage );
//   if (Random.Int( 3 ) == 0) {
//       Buff.affect( enemy, Ooze.class ).set( Ooze.DURATION );
//       enemy.sprite.burst( 0x000000, 5 );
//   }
//   if (pumpedUp > 0) {
//       PixelScene.shake( 3, 0.2f );
//   }
//   return damage;
int32_t Goo::attackProc(Char* enemy, int32_t damage) {
	// super.attackProc: Mob does not override it, so this is Char's.
	damage = Mob::attackProc(enemy, damage);

	if (Random::Int(3) == 0) {
		buffs::Buff::affect<buffs::Ooze>(refOf(enemy), kOoze)
			->set(buffs::Ooze::DURATION);
		// Java: enemy.sprite.burst( 0x000000, 5 );
		if (enemy != nullptr && enemy->sprite != nullptr) {
			enemy->sprite->burst(0x000000, 5);
		}
		// Linker anchor, not a call: see kLinkOoze.
		(void)kLinkOoze;
	}

	if (pumpedUp > 0) {
		// PixelScene IS ported; the screen shake is harmless UI state.
		scenes::PixelScene::shake(3.0f, 0.2f);
	}

	return damage;
}

// Java: @Override public void updateSpriteState() (:170-176)
void Goo::updateSpriteState() {
	Mob::updateSpriteState();

	if (pumpedUp > 0) {
		// Java: ((GooSprite)sprite).pumpUp( pumpedUp );
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<sprites::GooSprite*>(
				static_cast<Char&>(*this).sprite)->pumpUp(pumpedUp);
		}
	}
}

// Java: @Override protected boolean doAttack( Char enemy ) (:179-228)
bool Goo::doAttack(Char* enemy) {
	sprites::CharSprite* const sprite = static_cast<Char&>(*this).sprite;

	if (pumpedUp == 1) {
		pumpedUp++;
		// Java: ((GooSprite)sprite).pumpUp( pumpedUp );
		if (sprite != nullptr) {
			static_cast<sprites::GooSprite*>(sprite)->pumpUp(pumpedUp);
		}
		spend(attackDelay());
		return true;
	}

	if (pumpedUp >= 2 || Random::Int((HP * 2 <= HT) ? 2 : 5) > 0) {
		levels::Level& level = levelOrThrow("Goo::doAttack()");
		const bool visible = heroFovAt(level, pos, "Goo::doAttack()");

		if (visible && sprite != nullptr) {
			// Java: if (pumpedUp >= 2) ((GooSprite)sprite).pumpAttack();
			//       else sprite.attack(enemy.pos);
			if (pumpedUp >= 2) {
				static_cast<sprites::GooSprite*>(sprite)->pumpAttack();
			} else {
				static_cast<sprites::GooSprite*>(sprite)->attack(enemy->pos);
			}
			// The animation completes through GooSprite's callback ->
			// Mob::onAttackComplete(); Java returns !visible.
			return false;
		}

		// Invisible, or headless (no sprite to animate): attack now. A null
		// sprite is Java's NPE; the port completes the action instead (the
		// Mob::doAttack headless policy).
		if (pumpedUp >= 2 && sprite != nullptr) {
			static_cast<sprites::GooSprite*>(sprite)->triggerEmitters();
		}
		// Java: attack(enemy) -- the final Char.attack(Char) dispatches to
		// Goo's four-argument override. C++ cannot override the frozen
		// non-virtual base, so spell the shadow explicitly.
		Goo::attack(enemy, 1.0f, 0.0f, 1.0f);
		buffs::Invisibility::dispel(*this);
		spend(attackDelay());
		return true;
	}

	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		pumpedUp += 2;
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Goo::doAttack(): enemy is null (Goo.java:213 reads "
				"enemy.cooldown())");
		}
		// don't want to overly punish players with slow move or attack speed
		// Java: GameMath.gate(attackDelay(),
		//                     (int)Math.ceil(enemy.cooldown()),
		//                     3*attackDelay())
		const float cooldown =
			static_cast<float>(static_cast<int32_t>(std::ceil(
				static_cast<double>(enemy->cooldown()))));
		spend(GameMath::gate(attackDelay(), cooldown, 3.0f * attackDelay()));
	} else {
		pumpedUp++;
		spend(attackDelay());
	}

	// Java: ((GooSprite)sprite).pumpUp( pumpedUp );
	if (sprite != nullptr) {
		static_cast<sprites::GooSprite*>(sprite)->pumpUp(pumpedUp);
	}

	levels::Level& level = levelOrThrow("Goo::doAttack()");
	if (heroFovAt(level, pos, "Goo::doAttack()")) {
		// Java: sprite.showStatus( WARNING, Messages.get(this, "!!!") );
		//       GLog.n( Messages.get(this, "pumpup") );
		if (sprite != nullptr) {
			sprite->showStatus(
				sprites::CharSprite::WARNING,
				messages::Messages::get(messageClass(), "!!!"));
		}
		utils::GLog::n(messages::Messages::get(messageClass(), "pumpup"));
	}

	return true;
}

// Java: @Override public boolean attack(Char enemy, float dmgMulti,
// float dmgBonus, float accMulti) (:231-241)
bool Goo::attack(Char* enemy, float dmgMulti, float dmgBonus, float accMulti) {
	const bool result = Char::attack(enemy, dmgMulti, dmgBonus, accMulti);
	if (pumpedUp > 0) {
		pumpedUp = 0;
		if (enemy == Dungeon::heroChar()) {
			Statistics::qualifiedForBossChallengeBadge = false;
			if (Statistics::bossScores.empty()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Goo::attack: bossScores length %d",
					static_cast<int>(Statistics::bossScores.size()));
			}
			Statistics::bossScores[0] -= 100;
		}
	}
	return result;
}

// Java: @Override protected boolean getCloser( int target ) (:244-250)
bool Goo::getCloser(int target) {
	if (pumpedUp != 0) {
		pumpedUp = 0;
		// Java: sprite.idle(); (Goo.java:247)
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->idle();
		}
	}
	return Mob::getCloser(target);
}

// Java: @Override protected boolean getFurther( int target ) (:253-259)
bool Goo::getFurther(int target) {
	if (pumpedUp != 0) {
		pumpedUp = 0;
		// Java: sprite.idle(); (Goo.java:256)
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->idle();
		}
	}
	return Mob::getFurther(target);
}

// Java: @Override public void damage(int dmg, Object src) (:262-280)
void Goo::damage(int32_t dmg, const Char::DamageSource& src) {
	levels::Level& level = levelOrThrow("Goo::damage()");
	// Java: if (!BossHealthBar.isAssigned()){
	//           BossHealthBar.assignBoss( this ); Dungeon.level.seal(); }
	if (!ui::BossHealthBar::isAssigned()) {
		ui::BossHealthBar::assignBoss(selfRef());
		level.seal();
	}

	const bool bleeding = (HP * 2 <= HT);
	Mob::damage(dmg, src);

	if ((HP * 2 <= HT) && !bleeding) {
		// Java (:270-273): BossHealthBar.bleed(true);
		//   sprite.showStatus(WARNING, Messages.get(this, "enraged"));
		//   ((GooSprite)sprite).spray(true); yell(Messages.get(this, "gluuurp"));
		ui::BossHealthBar::bleed(true);
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->showStatus(
				sprites::CharSprite::WARNING,
				messages::Messages::get(messageClass(), "enraged"));
			static_cast<sprites::GooSprite*>(
				static_cast<Char&>(*this).sprite)->spray(true);
		}
		yell(messages::Messages::get(messageClass(), "gluuurp"));
	}

	// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
	//       if (lock != null && !isImmune(src.getClass())
	//               && !isInvulnerable(src.getClass())){
	//           if (STRONGER_BOSSES) lock.addTime(dmg);
	//           else                lock.addTime(dmg*1.5f);
	//       }
	// A hero-owned buff query: with no hero Java has nothing to query.
	if (Char* const hero = Dungeon::heroChar()) {
		if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
			if (!isImmune(src) && !isInvulnerable(src.className)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->addTime(static_cast<float>(dmg));
				} else {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmg) * 1.5f);
				}
			}
		}
	}
}

// Java: @Override public void die( Object cause ) (:283-309)
void Goo::die() {
	Mob::die();

	// Java: Dungeon.level.unseal();
	levels::Level& level = levelOrThrow("Goo::die()");
	level.unseal();

	// Java: GameScene.bossSlain(); -- the boss-slain banner and music, UI
	// only (GameScene has no bossSlain in the port).

	// Java: Dungeon.level.drop( new WornKey( Dungeon.depth ), pos )
	//           .sprite.drop();
	const spd::Ref<items::Heap> keyHeap =
		level.drop(spd::makeRef<items::keys::WornKey>(Dungeon::depth), pos);
	if (keyHeap != nullptr && keyHeap->sprite != nullptr) {
		keyHeap->sprite->drop();
	}

	// Java (:292-300): 60% chance of 2 blobs, 30% chance of 3, 10% chance
	// for 4. Average of 2.5.
	const float blobWeights[5] = {0.0f, 0.0f, 6.0f, 3.0f, 1.0f};
	const int blobs = Random::chances(blobWeights, 5);
	for (int i = 0; i < blobs; i++) {
		int32_t ofs;
		do {
			ofs = PathFinder::NEIGHBOURS8[
				static_cast<size_t>(Random::Int(8))];
		} while (!passableAt(level, pos + ofs, "Goo::die()"));
		const spd::Ref<items::Heap> heap =
			level.drop(spd::makeRef<items::quest::GooBlob>(), pos + ofs);
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop(pos);
		}
	}

	Badges::validateBossSlain();
	if (Statistics::qualifiedForBossChallengeBadge) {
		Badges::validateBossChallengeCompleted();
	}
	if (Statistics::bossScores.empty()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Goo::die(): bossScores length 0");
	}
	Statistics::bossScores[0] += 1000;

	yell(messages::Messages::get(messageClass(), "defeated"));
}

// Java: @Override public void notice() (:312-324)
void Goo::notice() {
	Mob::notice();

	levels::Level& level = levelOrThrow("Goo::notice()");
	if (!ui::BossHealthBar::isAssigned()) {
		ui::BossHealthBar::assignBoss(selfRef());
		level.seal();
		yell(messages::Messages::get(messageClass(), "notice"));
		for (const spd::Ref<Actor>& a : Actor::chars()) {
			Char* const ch = a->asChar();
			if (ch != nullptr &&
			    std::strcmp(
			        ch->javaClassName(),
			        "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
			        "DriedRose$GhostHero") == 0) {
				static_cast<items::artifacts::DriedRose::GhostHero*>(ch)
					->sayBoss();
			}
		}
	}
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:330-336)
void Goo::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(PUMPEDUP, pumpedUp);
	bundle.putInt(HEALINC, healInc);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:339-348)
void Goo::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);

	pumpedUp = bundle.getInt(PUMPEDUP);

	// Java: if (state != SLEEPING) BossHealthBar.assignBoss(this);
	//       if ((HP*2 <= HT)) BossHealthBar.bleed(true);
	// The bar assignment needs a Ref<Mob>, and a bundle restore constructs the
	// object through the registry factory before any shared owner exists
	// (Mob::selfRef would refuse), so it is skipped; bleed() is pure UI state
	// and is skipped with it. Neither changes game state.

	healInc = bundle.getInt(HEALINC);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
