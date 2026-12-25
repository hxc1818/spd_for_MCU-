// SPD-MCU -- port of ...actors.mobs.GreatCrab. See GreatCrab.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GreatCrab.h"

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab";

// The classes the Java body names by Class literal / instanceof.
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kClericSpell =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.ClericSpell";

const messages::MessageClass* greatCrabMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char",
		&kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kCrabClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab",
		&kMobClass};
	static const messages::MessageClass kGreatCrabClass{kName, &kCrabClass};
	return &kGreatCrabClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab", GreatCrab);

}  // namespace

// Java's instance initializer (:42-58).
GreatCrab::GreatCrab() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GreatCrabSprite";

	HP = HT = 25;
	defenseSkill_ = 0;  // see damage()
	baseSpeed = 1.0f;

	EXP = 6;

	// Java: WANDERING = new Wandering(); state = WANDERING;
	WANDERING = spd::makeRef<Wandering>(*this);
	state = WANDERING;

	// Java: loot = new MysteryMeat().quantity(2); lootChance = 1f;
	// Mob's single Object slot is split (Mob.h): MysteryMeat is unported and
	// the Item-instance form is not representable, so the Class slot keeps the
	// dotted name (the Eye/Dewdrop convention) -- quantity(2) is lost and
	// createLoot() refuses at the unported item.
	loot = kMysteryMeat;
	lootChance_ = 1.0f;

	properties_.add(Char::Property::MINIBOSS);
}

const char* GreatCrab::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean getCloser( int target ) (:62-73)
//   //this is used so that the crab remains slower, but still detects the
//   //player at the expected rate.
//   moving++;
//   if (moving < 3) {
//       return super.getCloser( target );
//   } else {
//       moving = 0;
//       return true;
//   }
//
// C++ SHADOW: see GreatCrab.h. Crab does not override getCloser, so super is
// Mob's.
bool GreatCrab::getCloser(int target) {
	moving++;
	if (moving < 3) {
		return Mob::getCloser(target);
	}
	moving = 0;
	return true;
}

// Java: @Override public void damage( int dmg, Object src ) (:75-92)
//   //crab blocks all wand damage from the hero if it sees them.
//   //Direct damage is negated, but add-on effects and environmental effects
//   //go through as normal.
//   if (enemySeen && state != SLEEPING && paralysed == 0
//           && (src instanceof Wand || src instanceof ClericSpell)
//           && enemy == Dungeon.hero && enemy.invisible == 0){
//       GLog.n( Messages.get(this, "noticed") );
//       sprite.showStatus( CharSprite.NEUTRAL, Messages.get(this, "def_verb") );
//       Sample.INSTANCE.play( Assets.Sounds.HIT_PARRY, 1, Random.Float(0.96f, 1.05f));
//       Statistics.questScores[0] -= 50;
//   } else {
//       super.damage( dmg, src );
//   }
void GreatCrab::damage(int32_t dmg, const Char::DamageSource& src) {
	Char* const hero = Dungeon::heroChar();

	// Java's && chain, in order.
	bool blocked = enemySeen && state != SLEEPING && paralysed == 0 &&
	               (src.isInstanceOf(kWand) ||
	                src.isInstanceOf(kClericSpell)) &&
	               enemy == hero;
	if (blocked) {
		// Java would NPE at enemy.invisible when both are null.
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GreatCrab::damage(): enemy is null (GreatCrab.java:84)");
		}
		blocked = enemy->invisible == 0;
	}

	if (blocked) {
		utils::GLog::n(
			messages::Messages::get(greatCrabMessageClass(), "noticed"));
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->showStatus(
				sprites::CharSprite::NEUTRAL,
				messages::Messages::get(greatCrabMessageClass(), "def_verb"));
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_PARRY, 1.0f,
				watabou::utils::Random::Float(0.96f, 1.05f));
		}
		if (Statistics::questScores.empty()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"GreatCrab::damage: questScores has no index 0 "
				"(GreatCrab.java:88)");
		}
		Statistics::questScores[0] -= 50;
	} else {
		Mob::damage(dmg, src);
	}
}

// Java: @Override public int defenseSkill( Char enemy ) (:94-112)
//   //crab blocks all melee attacks from its current target
//   if (enemySeen && state != SLEEPING && paralysed == 0
//           && enemy == this.enemy && enemy.invisible == 0){
//       if (sprite != null && sprite.visible) {
//           Sample.INSTANCE.play(Assets.Sounds.HIT_PARRY, 1, Random.Float(0.96f, 1.05f));
//           GLog.n( Messages.get(this, "noticed") );
//       }
//       if (enemy == Dungeon.hero){
//           Statistics.questScores[0] -= 50;
//       }
//       return INFINITE_EVASION;
//   }
//   return super.defenseSkill( enemy );
int32_t GreatCrab::defenseSkill(Char* enemy) {
	// Java's && chain, in order.
	bool blocked = enemySeen && state != SLEEPING && paralysed == 0 &&
	               enemy == this->enemy;
	if (blocked) {
		// Java would NPE at enemy.invisible when both are null.
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GreatCrab::defenseSkill(): enemy is null "
				"(GreatCrab.java:100)");
		}
		blocked = enemy->invisible == 0;
	}

	if (blocked) {
		if (static_cast<Char&>(*this).sprite != nullptr &&
		    static_cast<Char&>(*this).sprite->visible) {
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_PARRY, 1.0f,
				watabou::utils::Random::Float(0.96f, 1.05f));
			utils::GLog::n(
				messages::Messages::get(greatCrabMessageClass(), "noticed"));
		}
		if (enemy == Dungeon::heroChar()) {
			if (Statistics::questScores.empty()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"GreatCrab::defenseSkill: questScores has no index 0 "
					"(GreatCrab.java:107)");
			}
			Statistics::questScores[0] -= 50;
		}
		return INFINITE_EVASION;
	}
	return Mob::defenseSkill(enemy);
}

// Java: @Override public void die( Object cause ) (:114-119)
//   super.die( cause );
//   Ghost.Quest.process();
//
// Ghost and its quest are unported, so Quest.process's guard
// (spawned && given && !processed && depth == Dungeon.depth, Ghost.java:368)
// can never hold in this build. The tail is a documented no-op exactly like
// Monk's Imp.Quest.oldProcess; wire it in when Ghost lands.
void GreatCrab::die() {
	Crab::die();
}

// ---------------------------------------------------------------------------
// GreatCrab$Wandering (:121-134)
// ---------------------------------------------------------------------------

// Java: @Override protected int randomDestination() (:123-133)
//   //of two potential wander positions, picks the one closest to the hero
//   int pos1 = super.randomDestination();
//   int pos2 = super.randomDestination();
//   PathFinder.buildDistanceMap(Dungeon.hero.pos, Dungeon.level.passable);
//   if (PathFinder.distance[pos2] < PathFinder.distance[pos1]){
//       return pos2;
//   } else {
//       return pos1;
//   }
int GreatCrab::Wandering::randomDestination() {
	const int pos1 = Mob::Wandering::randomDestination();
	const int pos2 = Mob::Wandering::randomDestination();

	// Dungeon.hero.pos is a Char-level read, so the heroChar seam answers it.
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GreatCrab::Wandering::randomDestination(): Dungeon.hero is null "
			"(GreatCrab.java:127)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GreatCrab::Wandering::randomDestination(): Dungeon.level is null "
			"(GreatCrab.java:127)");
	}
	PathFinder::buildDistanceMap(hero->pos, Dungeon::level->passable);

	// Both cells come from Level::randomDestination, so they are in range;
	// distance has the level's length after the build above.
	if (PathFinder::distance[static_cast<size_t>(pos2)] <
	    PathFinder::distance[static_cast<size_t>(pos1)]) {
		return pos2;
	}
	return pos1;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
