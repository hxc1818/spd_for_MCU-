// SPD-MCU -- port of ...actors.mobs.FetidRat. See FetidRat.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FetidRat.h"

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StenchGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat";

// The classes the Java body names by Class literal.
const char* const kStenchGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";

// StenchGas is named here only as a string (findClass) and through the
// Class* that Blob::seed takes, so this TU would otherwise reference no
// out-of-line StenchGas symbol. A static library then drops StenchGas.cpp.obj
// and its SPD_REGISTER_CLASS initializer never runs, which is exactly the
// IllegalStateException defenseProc() throws ("StenchGas is not registered").
// This never-called thunk supplies the missing reference: constructing a
// StenchGas names StenchGas::StenchGas() and its vtable. The volatile read in
// defenseProc() stops the optimiser from discarding it -- Burning.cpp's
// kLinkFire pattern.
spd::Ref<blobs::StenchGas> (*volatile const kLinkStenchGas)() = []() {
	return spd::makeRef<blobs::StenchGas>();
};

// Ooze has the same shape: Buff::affect takes its dotted name and the result
// is only used through virtual calls (set), so no out-of-line Ooze symbol
// would be referenced. Constructing one in a never-called thunk keeps its
// registration.
spd::Ref<buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<buffs::Ooze>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat", FetidRat);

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
			"FetidRat::attackProc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char> (FetidRat.java:68)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

}  // namespace

// Java's instance initializer (:39-52), plus the immunity block (:108-110).
FetidRat::FetidRat() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FetidRatSprite";

	HP = HT = 20;
	defenseSkill_ = 5;

	EXP = 4;

	// Java: WANDERING = new Wandering(); state = WANDERING;
	WANDERING = spd::makeRef<Wandering>(*this);
	state = WANDERING;

	properties_.add(Char::Property::MINIBOSS);
	properties_.add(Char::Property::DEMONIC);

	// Java (:108-110): { immunities.add( StenchGas.class ); }
	immunities.add(spd::String(kStenchGas));
}

const char* FetidRat::javaClassName() const {
	return kName;
}

// Java: return 12; (:56)
int32_t FetidRat::attackSkill(Char* target) {
	(void)target;
	return 12;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 2); (:61)
// super is Rat's drRoll (Char's draw, then NormalIntRange(0, 1)), so Rat::drRoll
// is called explicitly to keep the two RNG draws in Java's order.
int32_t FetidRat::drRoll() {
	const int32_t base = Rat::drRoll();
	return base + Random::NormalIntRange(0, 2);
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:64-76)
//   damage = super.attackProc( enemy, damage );
//   if (Random.Int(3) == 0) {
//       Buff.affect(enemy, Ooze.class).set( Ooze.DURATION );
//       if (enemy == Dungeon.hero && !Dungeon.level.water[enemy.pos]){
//           Statistics.questScores[0] -= 50;
//       }
//   }
//   return damage;
int32_t FetidRat::attackProc(Char* enemy, int32_t damage) {
	// Rat does not override attackProc(), so super is Mob/Char's.
	damage = Mob::attackProc(enemy, damage);

	if (Random::Int(3) == 0) {
		const spd::Ref<buffs::Ooze> ooze =
			buffs::Buff::affect<buffs::Ooze>(refOf(enemy), kOoze);
		ooze->set(buffs::Ooze::DURATION);
		// Linker anchor, not a call: see kLinkOoze. The volatile load is what
		// keeps Ooze.cpp.obj (and its registration) in the link.
		(void)kLinkOoze;

		// Java's && short-circuits: the level is read only for the hero.
		if (enemy == Dungeon::heroChar()) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"FetidRat::attackProc(): Dungeon.level is null "
					"(FetidRat.java:70)");
			}
			if (!Dungeon::level->water[static_cast<size_t>(enemy->pos)]) {
				if (Statistics::questScores.empty()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"FetidRat::attackProc(): questScores has no index "
						"0 (FetidRat.java:71)");
				}
				Statistics::questScores[0] -= 50;
			}
		}
	}

	return damage;
}

// Java: @Override public int defenseProc( Char enemy, int damage ) (:78-84)
//   GameScene.add(Blob.seed(pos, 20, StenchGas.class));
//   return super.defenseProc(enemy, damage);
int32_t FetidRat::defenseProc(Char* enemy, int32_t damage) {
	const spd::Class* const stenchGasClass = spd::findClass(kStenchGas);
	if (stenchGasClass == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"FetidRat::defenseProc: StenchGas is not registered");
	}

	// GameScene.add = Actor.add + the blob sprite. The actor half is ported;
	// the sprite half is guarded when a scene exists (the headless build has
	// none) -- Burning.cpp's Fire seeding.
	const spd::Ref<blobs::Blob> gas =
		blobs::Blob::seed(pos, 20, stenchGasClass);
	Actor::add(gas);
	// Linker anchor, not a call: see kLinkStenchGas.
	(void)kLinkStenchGas;
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"FetidRat::defenseProc: GameScene::addBlobSprite is not ported "
			"(FetidRat.java:81, GameScene.java:1147-1152)");
	}

	// Rat does not override defenseProc(), so super is Mob's.
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public void die( Object cause ) (:86-91)
//   super.die( cause );
//   Ghost.Quest.process();
//
// Ghost and its quest are unported (no Ghost TU exists), so Quest.process's
// guard -- spawned && given && !processed && depth == Dungeon.depth
// (Ghost.java:368) -- can never hold in this build: `spawned` is only set by
// Quest.spawn, which nothing can call. The tail is therefore a documented
// no-op, exactly like Monk's Imp.Quest.oldProcess; wire it in when Ghost lands.
void FetidRat::die() {
	Rat::die();
}

// ---------------------------------------------------------------------------
// FetidRat$Wandering (:93-106)
// ---------------------------------------------------------------------------

// Java: @Override protected int randomDestination() (:95-105)
//   //of two potential wander positions, picks the one closest to the hero
//   int pos1 = super.randomDestination();
//   int pos2 = super.randomDestination();
//   PathFinder.buildDistanceMap(Dungeon.hero.pos, Dungeon.level.passable);
//   if (PathFinder.distance[pos2] < PathFinder.distance[pos1]){
//       return pos2;
//   } else {
//       return pos1;
//   }
int FetidRat::Wandering::randomDestination() {
	const int pos1 = Mob::Wandering::randomDestination();
	const int pos2 = Mob::Wandering::randomDestination();

	// Dungeon.hero.pos is a Char-level read, so the heroChar seam answers it.
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"FetidRat::Wandering::randomDestination(): Dungeon.hero is null "
			"(FetidRat.java:99)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"FetidRat::Wandering::randomDestination(): Dungeon.level is null "
			"(FetidRat.java:99)");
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
