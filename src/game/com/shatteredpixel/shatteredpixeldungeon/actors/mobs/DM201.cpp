// SPD-MCU -- port of ...actors.mobs.DM201. See DM201.h for the scope, the
// guards and the shadow notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM201.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201";

// Java: src instanceof Corruption (:56).
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201", DM201);

// Java: GameScene.add(Blob.seed(enemy.pos, 15, CorrosiveGas.class)
//                        .setStrength(8)); (:74)
// CorrosiveGas is NOT ported. Refuse at the boundary instead of silently
// skipping the gas (DM201.java:74-79).
[[noreturn]] void corrosiveGasUnported() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"DM201::zap() is not implemented yet: it needs "
		"actors.blobs.CorrosiveGas and Blob.setStrength (DM201.java:74-79), "
		"which are not ported");
}

// Java: Dungeon.level.drop( new MetalShard(), pos + ofs ).sprite.drop( pos );
// (:108). MetalShard is NOT ported, Dungeon::drop is a loud stub (Heap is
// unported) and Heap.sprite.drop is pure VFX. Refuse instead of skipping.
[[noreturn]] void metalShardUnported() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"DM201::rollToDropLoot() is not implemented yet: it needs "
		"items.quest.MetalShard and Dungeon.level.drop "
		"(Heap.sprite.drop is VFX), which are not ported (DM201.java:108)");
}

}  // namespace

// Java's instance initializer (:37-45). DM200's initializer already ran.
DM201::DM201() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.DM201Sprite";

	HP = HT = 120;

	properties_.add(Char::Property::IMMOVABLE);

	// Java: HUNTING = new Hunting(); -- replaces DM200's Hunting instance.
	HUNTING = spd::makeRef<Hunting>(*this);
}

const char* DM201::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 15, 25 ); (:49)
int32_t DM201::damageRoll() {
	return Random::NormalIntRange(15, 25);
}

// Java: (:54-63)
//   if (!(src instanceof Corruption)) {
//       if ((src instanceof Char
//               && !Dungeon.level.adjacent(pos, ((Char) src).pos))
//               || enemy == null
//               || !Dungeon.level.adjacent(pos, enemy.pos)) {
//           threatened = true;
//       }
//   }
//   super.damage(dmg, src);
void DM201::damage(int32_t dmg, const Char::DamageSource& src) {
	if (!src.isInstanceOf(kCorruption)) {
		// Java's `||` short-circuits left to right: the enemy adjacency is
		// only read when the Char clause did not already decide, and
		// Dungeon.level is only dereferenced where Java does.
		bool threatens = false;
		if (src.character != nullptr) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"DM201::damage(): Dungeon.level is null (Java NPEs at "
					"Dungeon.level.adjacent, DM201.java:57)");
			}
			threatens = !Dungeon::level->adjacent(pos, src.character->pos);
		}
		if (!threatens) {
			if (enemy == nullptr) {
				threatens = true;
			} else {
				if (!Dungeon::level) {
					spd::throwJavaException(
						"NullPointerException",
						"DM201::damage(): Dungeon.level is null (Java NPEs "
						"at Dungeon.level.adjacent, DM201.java:58)");
				}
				threatens = !Dungeon::level->adjacent(pos, enemy->pos);
			}
		}
		if (threatens) {
			threatened = true;
		}
	}
	// Java: super.damage(dmg, src); -- DM200 does not override damage, so
	// this is Mob's.
	Mob::damage(dmg, src);
}

// Java: public void onZapComplete() (:65-68) -- C++ shadow of DM200's
// non-virtual method (see DM201.h).
void DM201::onZapComplete() {
	zap();
	next();
}

// Java: private void zap() (:70-81)
//   threatened = false;
//   spend(TICK);
//   GameScene.add(Blob.seed(enemy.pos, 15, CorrosiveGas.class).setStrength(8));
//   for (int i : PathFinder.NEIGHBOURS8) {
//       if (!Dungeon.level.solid[enemy.pos+i]) {
//           GameScene.add(Blob.seed(enemy.pos + i, 5,
//                                   CorrosiveGas.class).setStrength(8));
//       }
//   }
void DM201::zap() {
	threatened = false;
	spend(TICK);
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos; refuse instead of dereferencing.
		spd::throwJavaException("NullPointerException",
		                        "DM201::zap(): enemy is null");
	}
	corrosiveGasUnported();
}

// Java: @Override protected boolean canVent(int target) (:83-86) -- false.
bool DM201::canVent(int target) {
	(void)target;
	return false;
}

// Java: @Override protected boolean getCloser(int target) (:88-91) -- false.
// C++ SHADOW of the non-virtual Mob::getCloser (see DM201.h).
bool DM201::getCloser(int target) {
	(void)target;
	return false;
}

// Java: @Override protected boolean getFurther(int target) (:93-96) -- false.
// C++ SHADOW of the non-virtual Mob::getFurther (see DM201.h).
bool DM201::getFurther(int target) {
	(void)target;
	return false;
}

// Java: (:98-109)
//   if (Dungeon.hero.lvl > maxLvl + 2) return;
//   super.rollToDropLoot();
//   int ofs;
//   do {
//       ofs = PathFinder.NEIGHBOURS8[Random.Int(8)];
//   } while (Dungeon.level.solid[pos + ofs]
//            && !Dungeon.level.passable[pos + ofs]);
//   Dungeon.level.drop( new MetalShard(), pos + ofs ).sprite.drop( pos );
void DM201::rollToDropLoot() {
	// Java: Dungeon.hero.lvl. A null hero is Java's NPE; a heroChar-only
	// stand-in cannot answer Hero-level reads, so only the real Dungeon.hero
	// field is used (same policy as Mob::rollToDropLoot).
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"DM201::rollToDropLoot(): Dungeon.hero is null (Java NPEs at "
			"Dungeon.hero.lvl, DM201.java:100)");
	}
	if (Dungeon::hero->lvl > maxLvl + 2) return;

	// Java: super.rollToDropLoot(); -- DM200 does not override it.
	Mob::rollToDropLoot();

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"DM201::rollToDropLoot(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.solid, DM201.java:107)");
	}
	levels::Level& level = *Dungeon::level;
	int32_t ofs;
	int32_t cell;
	do {
		ofs = PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
		cell = pos + ofs;
		// Java indexes the level arrays unchecked and throws
		// ArrayIndexOutOfBoundsException at the map edge; refuse instead of
		// reading out of bounds.
		if (cell < 0 ||
		    static_cast<size_t>(cell) >= level.solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"DM201::rollToDropLoot(): neighbour cell %d is outside the "
				"level", cell);
		}
	} while (level.solid[static_cast<size_t>(cell)] &&
	         !level.passable[static_cast<size_t>(cell)]);

	metalShardUnported();
}

// Java: private class Hunting extends Mob.Hunting (:111-130)
//   public boolean act( boolean enemyInFOV, boolean justAlerted ) {
//       if (threatened && enemyInFOV){
//           if (sprite != null
//                   && (sprite.visible || enemy.sprite.visible)) {
//               sprite.zap( enemy.pos );
//               return false;
//           } else {
//               zap();
//               return true;
//           }
//       } else {
//           return super.act( enemyInFOV, justAlerted );
//       }
//   }
bool DM201::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (dm_.threatened && enemyInFOV) {
		// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible))
		// { sprite.zap(enemy.pos); return false; } else { zap(); return true; }
		// With a null sprite the condition is false and the else branch is
		// exact. A non-null sprite would need CharSprite.visible, which is
		// not ported, so refuse instead of guessing the branch.
		if (dm_.Char::sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"DM201::Hunting::act(): the sprite.zap branch needs "
				"CharSprite, which is not ported (DM201.java:117-122)");
		}
		dm_.zap();
		return true;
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
