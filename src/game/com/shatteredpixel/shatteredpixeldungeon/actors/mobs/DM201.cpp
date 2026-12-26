// SPD-MCU -- port of ...actors.mobs.DM201. See DM201.h for the scope, the
// guards and the shadow notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM201.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/MetalShard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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

// Java: CorrosiveGas.class (:74, :77).
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";

// CorrosiveGas is reached by NAME through the registry (Blob::seed) and by the
// unchecked cast in seedGas(), so a static library could drop CorrosiveGas.cpp
// and its SPD_REGISTER_CLASS initializer. This never-called thunk supplies the
// missing reference; the volatile read in zap() stops the optimiser from
// discarding it (DM200.cpp's toxicGasClass pattern).
spd::Ref<blobs::CorrosiveGas> (*volatile const kLinkCorrosiveGas)() = []() {
	return spd::makeRef<blobs::CorrosiveGas>();
};

// Java: GameScene.add(gas) (GameScene.java:1147-1152) is
//   Actor.add(gas);
//   if (scene != null) scene.addBlobSprite(gas);
// The sprite half is rendering-only; Actor.add is the scheduler half, exactly
// Java: GameScene.add(blob) -- Actor.add plus a blob sprite.
void addGas(const spd::Ref<blobs::Blob>& gas) {
	scenes::GameScene::add(gas);
}

// Java: Blob.seed(cell, amount, CorrosiveGas.class).setStrength(8) -- the
// seed's generic T is CorrosiveGas, so the Java code needs no cast; the port's
// seed returns Blob and performs the same unchecked downcast Java's generics
// erased to.
void seedGas(int32_t cell, int32_t amount, const spd::Class* type) {
	const spd::Ref<blobs::Blob> gas = blobs::Blob::seed(cell, amount, type);
	if (!gas) {
		// Blob.seed only returns null for an unregistered class, checked by
		// the caller; GameScene.add(null) would NPE at Actor.add.
		spd::throwJavaException(
			"NullPointerException",
			"DM201::zap(): Blob.seed returned null");
	}
	static_cast<blobs::CorrosiveGas&>(*gas).setStrength(8);
	addGas(gas);
}

// Java: Dungeon.level.drop( new MetalShard(), pos + ofs ).sprite.drop( pos );
// (:108). The heap drop is the real Level body; Heap.sprite.drop is pure VFX.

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

	// Linker anchor, not a call: see kLinkCorrosiveGas.
	(void)kLinkCorrosiveGas;

	const spd::Class* const gasType = spd::findClass(kCorrosiveGas);
	if (gasType == nullptr) {
		// Java: Blob.seed -> Reflection.newInstance(null) NPEs when the class
		// is not registered.
		spd::throwJavaException(
			"NullPointerException",
			"DM201::zap(): CorrosiveGas is not registered");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"DM201::zap(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.solid, DM201.java:76)");
	}
	levels::Level& level = *Dungeon::level;

	// Java: GameScene.add(Blob.seed(enemy.pos, 15, CorrosiveGas.class)
	//                        .setStrength(8));
	seedGas(enemy->pos, 15, gasType);
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int32_t cell = enemy->pos + i;
		// Java indexes solid[] unchecked and throws at the map edge.
		if (cell < 0 || static_cast<size_t>(cell) >= level.solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"DM201::zap(): neighbour cell %d is outside the level", cell);
		}
		if (!level.solid[static_cast<size_t>(cell)]) {
			// Java: GameScene.add(Blob.seed(enemy.pos + i, 5,
			//         CorrosiveGas.class).setStrength(8));
			seedGas(cell, 5, gasType);
		}
	}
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

	// Java: Dungeon.level.drop( new MetalShard(), pos + ofs ).sprite.drop( pos );
	const spd::Ref<items::Heap> heap =
		level.drop(spd::makeRef<items::quest::MetalShard>(), cell);
	(void)heap;  // Heap.sprite.drop(pos) is VFX only.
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
		if (dm_.Char::sprite != nullptr) {
			// Java's short-circuit: enemy.sprite is only read when the mob's
			// own sprite is not visible.
			bool visible = dm_.Char::sprite->visible;
			if (!visible) {
				if (dm_.enemy == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"DM201::Hunting::act(): enemy is null (Java NPE'd "
						"at enemy.sprite.visible, DM201.java:120)");
				}
				if (dm_.enemy->sprite == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"DM201::Hunting::act(): enemy.sprite is null (Java "
						"NPE'd at enemy.sprite.visible, DM201.java:120)");
				}
				visible = dm_.enemy->sprite->visible;
			}
			if (visible) {
				if (dm_.enemy == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"DM201::Hunting::act(): enemy is null (Java NPE'd "
						"at enemy.pos, DM201.java:121)");
				}
				// CharSprite::zap is non-virtual, so this reaches the base
				// animation; DM201Sprite::zap's corrosion tint is a SHADOW
				// (see DM201Sprite.h) and is skipped, like every other
				// non-virtual sprite override in the port.
				dm_.Char::sprite->zap(dm_.enemy->pos);
				return false;
			}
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
