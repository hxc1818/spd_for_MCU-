// SPD-MCU -- port of ...actors.mobs.GnollTrickster. See GnollTrickster.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollTrickster.h"

#include <memory>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollTrickster";

// Java: private static final String COMBO = "combo"; (:162)
const char* const COMBO = "combo";

// The classes the Java body names by Class literal.
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

// Fire/Burning/Poison are named here only as strings (findClass and
// Buff::affect) and used through virtual calls, so this TU would reference no
// out-of-line symbol of theirs and a static library could drop their TUs along
// with their SPD_REGISTER_CLASS initializers. These never-called thunks supply
// the missing references; the volatile reads in attackProc() stop the
// optimiser from discarding them -- Burning.cpp's kLinkFire pattern.
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<buffs::Poison>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollTrickster",
	GnollTrickster);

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
			"GnollTrickster::attackProc: %s has no shared owner, so "
			"Buff::affect cannot take a Ref<Char> (GnollTrickster.java:96)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// The registry entry Fire is registered under (Fire.cpp). Null would mean the
// registry lost it, which is a wiring bug, not a game state.
const spd::Class* fireClass() {
	const spd::Class* const cls = spd::findClass(kFire);
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"GnollTrickster::attackProc: Fire is not registered; cannot "
			"seed the fire blob");
	}
	return cls;
}

}  // namespace

// Java's instance initializer (:45-61).
GnollTrickster::GnollTrickster() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GnollTricksterSprite";

	HP = HT = 20;
	defenseSkill_ = 5;

	EXP = 5;

	// Java: WANDERING = new Wandering(); state = WANDERING;
	WANDERING = spd::makeRef<Wandering>(*this);
	state = WANDERING;

	// Java: loot = Generator.Category.MISSILE; lootChance = 1f;
	// Gnoll's initializer set the Class slot to Gold, so it is cleared.
	loot = nullptr;
	lootCategory = items::Generator::Category::MISSILE;
	lootChance_ = 1.0f;

	properties_.add(Char::Property::MINIBOSS);
}

const char* GnollTrickster::javaClassName() const {
	return kName;
}

// Java: return 16; (:67)
int32_t GnollTrickster::attackSkill(Char* target) {
	(void)target;
	return 16;
}

// Java: @Override protected boolean canAttack( Char enemy ) (:70-74)
//   return !Dungeon.level.adjacent( pos, enemy.pos )
//           && (super.canAttack(enemy)
//               || new Ballistica( pos, enemy.pos, Ballistica.PROJECTILE)
//                      .collisionPos == enemy.pos);
bool GnollTrickster::canAttack(Char* enemy) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::canAttack(): Dungeon.level is null "
			"(GnollTrickster.java:72)");
	}
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::canAttack(): enemy is null "
			"(GnollTrickster.java:72)");
	}

	// Java's && short-circuits: adjacent enemies never build a trajectory.
	if (Dungeon::level->adjacent(pos, enemy->pos)) {
		return false;
	}
	if (Mob::canAttack(enemy)) {
		return true;
	}

	const mechanics::Ballistica bolt(
		pos, enemy->pos, mechanics::Ballistica::PROJECTILE);
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::canAttack(): Ballistica.collisionPos is null "
			"(GnollTrickster.java:73 unboxes it)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:76-104)
int32_t GnollTrickster::attackProc(Char* enemy, int32_t damage) {
	// Gnoll does not override attackProc(), so super is Mob/Char's.
	damage = Mob::attackProc(enemy, damage);

	// Java: if (combo >= 1){ Statistics.questScores[0] -= 50; } (:80-83)
	// (the score loss is on-hit instead of on-attack because it is tied to
	// the combo).
	if (combo >= 1) {
		if (Statistics::questScores.empty()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"GnollTrickster::attackProc(): questScores has no index 0 "
				"(GnollTrickster.java:82)");
		}
		Statistics::questScores[0] -= 50;
	}

	// Java: combo++; int effect = Random.Int(4)+combo; (:86-87)
	combo++;
	const int32_t effect = Random::Int(4) + combo;

	// Java: if (effect > 2) { (:89)
	if (effect > 2) {
		// Java's `effect >=6 && enemy.buff(Burning.class) == null`
		// short-circuits: the buff query only happens for a strong hit.
		bool burn = false;
		if (effect >= 6) {
			if (enemy == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"GnollTrickster::attackProc(): enemy is null "
					"(GnollTrickster.java:91)");
			}
			burn = enemy->buff(kBurning) == nullptr;
		}

		if (burn) {
			// Java: if (Dungeon.level.flamable[enemy.pos]) {
			//           GameScene.add(Blob.seed(enemy.pos, 4, Fire.class));
			//       } (:93-95)
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"GnollTrickster::attackProc(): Dungeon.level is null "
					"(GnollTrickster.java:93)");
			}
			if (Dungeon::level->flamable[static_cast<size_t>(enemy->pos)]) {
				const spd::Ref<blobs::Blob> fire =
					blobs::Blob::seed(enemy->pos, 4, fireClass());
				Actor::add(fire);
				// Linker anchor, not a call: see kLinkFire.
				(void)kLinkFire;
				if (scenes::GameScene::scene != nullptr) {
					spd::throwJavaException(
						"UnsupportedOperationException",
						"GnollTrickster::attackProc: GameScene::addBlobSprite "
						"is not ported (GnollTrickster.java:94)");
				}
			}
			// Java: Buff.affect(enemy, Burning.class).reignite( enemy );
			// (:96)
			buffs::Buff::affect<buffs::Burning>(refOf(enemy), kBurning)
				->reignite(*enemy);
			// Linker anchor, not a call: see kLinkBurning.
			(void)kLinkBurning;
		} else {
			// Java: Buff.affect(enemy, Poison.class).set((effect - 1));
			// (:99)
			buffs::Buff::affect<buffs::Poison>(refOf(enemy), kPoison)
				->set(static_cast<float>(effect - 1));
			// Linker anchor, not a call: see kLinkPoison.
			(void)kLinkPoison;
		}
	}
	return damage;
}

// Java: @Override protected boolean getCloser( int target ) (:106-114)
//   combo = 0; //if he's moving, he isn't attacking, reset combo.
//   if (state == HUNTING) {
//       return enemySeen && getFurther( target );
//   } else {
//       return super.getCloser( target );
//   }
//
// C++ SHADOW: see GnollTrickster.h. Direct calls dispatch here; Mob's AI calls
// Mob::getCloser on a Mob& and skips this body.
bool GnollTrickster::getCloser(int target) {
	combo = 0;
	if (state == HUNTING) {
		// Java's && short-circuits: getFurther() is skipped when the enemy
		// was not seen.
		return enemySeen && getFurther(target);
	}
	return Mob::getCloser(target);
}

// Java: @Override public void aggro( Char ch ) (:116-124)
//   // cannot be aggroed to something it can't see
//   // skip this check if FOV isn't initialized
//   if (ch == null || fieldOfView == null
//           || fieldOfView.length != Dungeon.level.length()
//           || fieldOfView[ch.pos]) {
//       super.aggro(ch);
//   }
//
// C++ SHADOW: see GnollTrickster.h (the Scorpio::aggro shape).
void GnollTrickster::aggro(Char* ch) {
	// Java's || short-circuits, so the null cases never touch the arrays.
	if (ch == nullptr || fieldOfView.empty()) {
		Mob::aggro(ch);
		return;
	}

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::aggro(): Dungeon.level is null "
			"(GnollTrickster.java:121)");
	}

	if (fieldOfView.size() !=
	    static_cast<size_t>(Dungeon::level->length())) {
		Mob::aggro(ch);
		return;
	}

	// Java indexes unchecked and throws AIOOBE for a stale position.
	if (ch->pos < 0 || static_cast<size_t>(ch->pos) >= fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"GnollTrickster::aggro(): ch.pos %d is outside fieldOfView[%d] "
			"(GnollTrickster.java:121)",
			ch->pos, static_cast<int>(fieldOfView.size()));
	}

	if (fieldOfView[static_cast<size_t>(ch->pos)] != 0) {
		Mob::aggro(ch);
	}
}

// Java: @Override public Item createLoot() (:126-138)
//   MissileWeapon drop = (MissileWeapon)super.createLoot();
//   drop.level(0);
//   if (drop.hasCurseEnchant()) drop.enchant(null);
//   drop.cursed = false;
//   drop.identify(false);
//   drop.quantity((drop.quantity()+1)/2); //half quantity, rounded up
//   return drop;
spd::Ref<items::Item> GnollTrickster::createLoot() {
	// Gnoll does not override createLoot(), so super is Mob's.
	const spd::Ref<items::Item> base = Mob::createLoot();

	// Java's unchecked cast/NPE: null has no level(), a non-missile throws
	// ClassCastException.
	if (base == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::createLoot(): super.createLoot() returned null "
			"(GnollTrickster.java:128)");
	}
	if (!base->isInstanceOf(kMissileWeapon)) {
		spd::throwJavaException(
			"ClassCastException",
			"GnollTrickster::createLoot(): %s is not a MissileWeapon "
			"(GnollTrickster.java:128)",
			base->javaClassName());
	}
	const spd::Ref<items::weapon::missiles::MissileWeapon> drop =
		std::static_pointer_cast<items::weapon::missiles::MissileWeapon>(base);

	drop->level(0);
	if (drop->hasCurseEnchant()) {
		drop->enchant(nullptr);
	}
	drop->cursed = false;
	drop->identify(false);
	drop->quantity((drop->quantity() + 1) / 2);
	return drop;
}

// Java: @Override public void die( Object cause ) (:140-145)
//   super.die( cause );
//   Ghost.Quest.process();
//
// Ghost and its quest are unported, so Quest.process's guard
// (spawned && given && !processed && depth == Dungeon.depth, Ghost.java:368)
// can never hold in this build. The tail is a documented no-op exactly like
// Monk's Imp.Quest.oldProcess; wire it in when Ghost lands.
void GnollTrickster::die() {
	Gnoll::die();
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:164-168)
void GnollTrickster::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(COMBO, combo);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:170-174)
// Java's JSONObject.getInt throws when the key is missing; the port's
// Bundle::getInt follows org.json's opt-style fallback and returns 0
// (compat/Bundle.cpp). A save written by storeInBundle round-trips exactly.
void GnollTrickster::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	combo = bundle.getInt(COMBO);
}

// ---------------------------------------------------------------------------
// GnollTrickster$Wandering (:147-160)
// ---------------------------------------------------------------------------

// Java: @Override protected int randomDestination() (:149-159)
//   //of two potential wander positions, picks the one closest to the hero
//   int pos1 = super.randomDestination();
//   int pos2 = super.randomDestination();
//   PathFinder.buildDistanceMap(Dungeon.hero.pos, Dungeon.level.passable);
//   if (PathFinder.distance[pos2] < PathFinder.distance[pos1]){
//       return pos2;
//   } else {
//       return pos1;
//   }
int GnollTrickster::Wandering::randomDestination() {
	const int pos1 = Mob::Wandering::randomDestination();
	const int pos2 = Mob::Wandering::randomDestination();

	// Dungeon.hero.pos is a Char-level read, so the heroChar seam answers it.
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::Wandering::randomDestination(): Dungeon.hero is "
			"null (GnollTrickster.java:153)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollTrickster::Wandering::randomDestination(): Dungeon.level is "
			"null (GnollTrickster.java:153)");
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
