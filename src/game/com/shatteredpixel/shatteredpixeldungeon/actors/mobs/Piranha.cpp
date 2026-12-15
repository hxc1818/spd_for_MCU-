// SPD-MCU -- port of ...actors.mobs.Piranha. See Piranha.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"

#include <cstddef>
#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/PhantomPiranha.h"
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
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";

// -fno-rtti class references, as exact dotted names.
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";

// Linker anchors, not calls. A static library drops a TU that nothing
// references by symbol; these thunks supply one reference each so the
// SPD_REGISTER_CLASS initializers of the named Buff/Blob TUs always run. The
// volatile reads in the bodies below stop the optimiser from discarding the
// thunks (GrippingTrap.cpp's kLinkCripple pattern).
spd::Ref<blobs::Electricity> (*volatile const kLinkElectricity)() = []() {
	return spd::makeRef<blobs::Electricity>();
};
spd::Ref<blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<blobs::Freezing>();
};
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<buffs::Levitation> (*volatile const kLinkLevitation)() = []() {
	return spd::makeRef<buffs::Levitation>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha", Piranha);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences. Java throws
// NullPointerException; the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
void requireLevelCell(const levels::Level& level, int32_t cell,
                      const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >=
	        static_cast<std::size_t>(level.length())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell level", where, cell,
			level.length());
	}
}

// The shared body of the three state overrides:
//   if (enemyInFOV) {
//       PathFinder.buildDistanceMap(enemy.pos, Dungeon.level.water,
//                                   viewDistance);
//       enemyInFOV = PathFinder.distance[pos] != Integer.MAX_VALUE;
//   }
// Deliberately not named fovAt/requireLevel: those are private Mob members
// that a name inside a Mob subclass would hide (Mob.h is frozen).
bool reachableThroughWater(Piranha& self, Char* enemy, int viewDistance,
                           const char* where) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: enemy is null (Java NPEs at enemy.pos)", where);
	}
	levels::Level& level = levelOrThrow(where);
	PathFinder::buildDistanceMap(enemy->pos, level.water, viewDistance);
	if (self.pos < 0 ||
	    static_cast<std::size_t>(self.pos) >= PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: pos %d outside the distance map", where, self.pos);
	}
	return PathFinder::distance[static_cast<std::size_t>(self.pos)] !=
	       INT32_MAX;
}

}  // namespace

// Java's instance initializer (:44-60) plus the second initializer block
// (:159-166). Java runs every initializer before the constructor body; the
// order below is the textual one and nothing here depends on it.
Piranha::Piranha() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.PiranhaSprite";

	baseSpeed = 2.0f;

	EXP = 0;

	// Java: loot = MysteryMeat.class; lootChance = 1f;
	// MysteryMeat is unported: the Class slot keeps the dotted name and
	// createLoot() refuses at the registry's unported stub.
	loot = kMysteryMeat;
	lootChance_ = 1.0f;

	// Java: SLEEPING = new Sleeping(); WANDERING = new Wandering();
	//       HUNTING = new Hunting(); state = SLEEPING;
	SLEEPING = spd::makeRef<Sleeping>(*this);
	WANDERING = spd::makeRef<Wandering>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
	state = SLEEPING;

	// Java's constructor body (:62-67).
	HP = HT = 10 + Dungeon::depth * 5;
	defenseSkill_ = 10 + Dungeon::depth * 2;

	// Java's second initializer block (:159-166):
	//   for (Class c : new BlobImmunity().immunities())
	//       if (c != Electricity.class && c != Freezing.class)
	//           immunities.add(c);
	//   immunities.add( Burning.class );
	// BlobImmunity is delivered by the buffs worker; its immunities() is
	// Buff's virtual accessor over the dotted names.
	const spd::Ref<buffs::BlobImmunity> blobImmunity =
		spd::makeRef<buffs::BlobImmunity>();
	for (const spd::String& c : blobImmunity->immunities()) {
		if (c != kElectricity && c != kFreezing) {
			immunities.add(c);
		}
	}
	immunities.add(spd::String(kBurning));

	(void)kLinkElectricity;
	(void)kLinkFreezing;
	(void)kLinkBurning;
	(void)kLinkLevitation;
}

const char* Piranha::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:69-81)
//   if (!Dungeon.level.water[pos] || flying) {
//       if (sprite != null && buff(Levitation.class) != null) {
//           sprite.emitter().burst( Speck.factory( Speck.JET ), 10 );
//       }
//       dieOnLand();
//       return true;
//   } else {
//       return super.act();
//   }
bool Piranha::act() {
	levels::Level& level = levelOrThrow("Piranha::act()");
	requireLevelCell(level, pos, "Piranha::act()");

	if (!level.water[static_cast<std::size_t>(pos)] || flying) {
		// Java's Speck emitter is sprite-side; the headless sprite is null
		// and a real one refuses.
		if (static_cast<Char&>(*this).sprite != nullptr &&
		    buff(kLevitation) != nullptr) {
			unportedMethod("Piranha::act()",
			               "PiranhaSprite's Speck.JET emitter burst "
			               "(Piranha.java:73-75)");
		}
		(void)kLinkLevitation;
		dieOnLand();
		return true;
	}
	return Mob::act();
}

// Java: @Override public int damageRoll() (:83-86)
//   return Random.NormalIntRange( Dungeon.depth, 4 + Dungeon.depth * 2 );
int32_t Piranha::damageRoll() {
	return Random::NormalIntRange(Dungeon::depth, 4 + Dungeon::depth * 2);
}

// Java: @Override public int attackSkill( Char target ) (:88-91)
//   return 20 + Dungeon.depth * 2;
int32_t Piranha::attackSkill(Char* target) {
	(void)target;
	return 20 + Dungeon::depth * 2;
}

// Java: @Override public int drRoll() (:93-96)
//   return super.drRoll() + Random.NormalIntRange(0, Dungeon.depth);
// Sequenced explicitly: both calls draw from Random and C++ does not order
// the operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super.drRoll() is Char's.
int32_t Piranha::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, Dungeon::depth);
}

// Java: @Override public boolean surprisedBy(Char enemy, boolean attacking)
// (:98-108)
//   if (enemy == Dungeon.hero && (!attacking
//           || ((Hero)enemy).canSurpriseAttack())){
//       if (fieldOfView == null || fieldOfView.length != Dungeon.level.length()){
//           fieldOfView = new boolean[Dungeon.level.length()];
//           Dungeon.level.updateFieldOfView( this, fieldOfView );
//       }
//       return state == SLEEPING || !fieldOfView[enemy.pos]
//               || enemy.invisible > 0;
//   }
//   return super.surprisedBy(enemy, attacking);
//
// The `(Hero)enemy` cast is narrowed to Char's virtual canSurpriseAttack():
// Hero is the only subclass and it overrides the method.
bool Piranha::surprisedBy(Char* enemy, bool attacking) {
	Char* const hero = Dungeon::heroChar();
	if (enemy == hero) {
		if (enemy == nullptr) {
			// Java: null == null is true, then the cast/dereference NPEs.
			spd::throwJavaException(
				"NullPointerException",
				"Piranha::surprisedBy(): enemy is null (Piranha.java:100)");
		}
		if (!attacking || enemy->canSurpriseAttack()) {
			levels::Level& level = levelOrThrow("Piranha::surprisedBy()");
			if (fieldOfView.empty() ||
			    fieldOfView.size() !=
			        static_cast<std::size_t>(level.length())) {
				fieldOfView.assign(
					static_cast<std::size_t>(level.length()), 0);
				level.updateFieldOfView(*this, fieldOfView);
			}
			requireLevelCell(level, enemy->pos,
			                 "Piranha::surprisedBy()");
			return state == SLEEPING ||
			       !fieldOfView[static_cast<std::size_t>(enemy->pos)] ||
			       enemy->invisible > 0;
		}
	}
	return Mob::surprisedBy(enemy, attacking);
}

// Java: public void dieOnLand() (:110-112) -- die( null );
void Piranha::dieOnLand() {
	die();
}

// Java: @Override public void die( Object cause ) (:114-120)
//   super.die( cause );
//   Statistics.piranhasKilled++;
//   Badges.validatePiranhasKilled();
void Piranha::die() {
	Mob::die();
	Statistics::piranhasKilled++;
	// Badges.validatePiranhasKilled() is an achievement hook with no game
	// state; Badges is unported, so it is skipped, not faked (the Armor.cpp
	// rule).
}

// Java: @Override public float spawningWeight() (:122-125) -- return 0;
float Piranha::spawningWeight() {
	return 0.0f;
}

// Java: @Override public boolean reset() (:127-130) -- return true;
bool Piranha::reset() {
	return true;
}

// Java: @Override protected boolean getCloser( int target ) (:132-146)
//   if (rooted) return false;
//   int step = Dungeon.findStep( this, target,
//           BArray.and(Dungeon.level.water, Dungeon.level.passable, null),
//           fieldOfView, true );
//   if (step != -1) { move( step ); return true; } else return false;
//
// C++ SHADOW of the non-virtual Mob::getCloser -- see Piranha.h.
bool Piranha::getCloser(int target) {
	if (rooted) {
		return false;
	}
	levels::Level& level = levelOrThrow("Piranha::getCloser()");
	BoolArray pass = BArray::and_(level.water, level.passable);
	const int step = Dungeon::findStep(*this, target, pass, fieldOfView, true);
	if (step != -1) {
		// Char::move(int), base-qualified because Mob::move(int, bool) hides
		// the one-argument overload (Java's final move(int) delegates to it).
		Char::move(step);
		return true;
	}
	return false;
}

// Java: @Override protected boolean getFurther( int target ) (:148-157)
//   int step = Dungeon.flee( this, target,
//           BArray.and(Dungeon.level.water, Dungeon.level.passable, null),
//           fieldOfView, true );
//   if (step != -1) { move( step ); return true; } else return false;
//
// C++ SHADOW of the non-virtual Mob::getFurther -- see Piranha.h.
bool Piranha::getFurther(int target) {
	levels::Level& level = levelOrThrow("Piranha::getFurther()");
	BoolArray pass = BArray::and_(level.water, level.passable);
	const int step = Dungeon::flee(*this, target, pass, fieldOfView, true);
	if (step != -1) {
		Char::move(step);
		return true;
	}
	return false;
}

// Java: public static Piranha random() (:206-213)
//   float altChance = 1/50f * RatSkull.exoticChanceMultiplier();
//   if (Random.Float() < altChance) return new PhantomPiranha();
//   else return new Piranha();
//
// TODO(RatSkull): RatSkull is unported; with no RatSkull equipped Java's
// trinketLevel() is -1 and the multiplier is exactly 1f, the only state this
// port can represent (the Elemental::random precedent).
spd::Ref<Piranha> Piranha::random() {
	const float altChance = 1 / 50.0f;
	if (Random::Float() < altChance) {
		return spd::makeRef<PhantomPiranha>();
	}
	return spd::makeRef<Piranha>();
}

// ---------------------------------------------------------------------------
// Piranha$Sleeping / $Wandering / $Hunting (:169-204)
// ---------------------------------------------------------------------------

// Java: private class Sleeping extends Mob.Sleeping (:169-179)
bool Piranha::Sleeping::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV) {
		enemyInFOV = reachableThroughWater(
			piranha_, piranha_.enemy, piranha_.viewDistance,
			"Piranha::Sleeping::act()");
	}
	return Mob::Sleeping::act(enemyInFOV, justAlerted);
}

// Java: private class Wandering extends Mob.Wandering (:181-191)
bool Piranha::Wandering::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV) {
		enemyInFOV = reachableThroughWater(
			piranha_, piranha_.enemy, piranha_.viewDistance,
			"Piranha::Wandering::act()");
	}
	return Mob::Wandering::act(enemyInFOV, justAlerted);
}

// Java: private class Hunting extends Mob.Hunting (:193-204)
bool Piranha::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV) {
		enemyInFOV = reachableThroughWater(
			piranha_, piranha_.enemy, piranha_.viewDistance,
			"Piranha::Hunting::act()");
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
