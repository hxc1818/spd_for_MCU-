// SPD-MCU -- port of ...actors.mobs.DM200. See DM200.h for the scope, the
// guards and the representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM200.h"

#include <climits>
#include <cmath>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200";

// Java: ToxicGas.class (:124, :126).
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

// Java: private static final String VENT_COOLDOWN = "vent_cooldown"; (:92)
const char* const VENT_COOLDOWN = "vent_cooldown";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200", DM200);

// Java: GameScene.add(gas) (GameScene.java:1147-1152) is
//   Actor.add(gas);
//   if (scene != null) scene.addBlobSprite(gas);
// GameScene::add(Blob) is not in the M1 GameScene port. Actor.add is the
// scheduler half; addBlobSprite is rendering-only and the sprite layer is
// unported, so it has no headless state to update.
void addGas(const spd::Ref<blobs::Blob>& gas) {
	Actor::add(gas);
}

// The registry entry for ToxicGas lives in ToxicGas.cpp together with its
// SPD_REGISTER_CLASS. Blob::seed resolves the gas by NAME at runtime, a lookup
// the linker cannot see, and a static library drops a translation unit that
// nothing references. Constructing one ToxicGas here keeps that TU (and its
// registration) in the link; an actor that is never added is inert.
const spd::Class* toxicGasClass() {
	static const spd::Class* const cls = []() -> const spd::Class* {
		const spd::Ref<blobs::ToxicGas> anchor =
			spd::makeRef<blobs::ToxicGas>();
		SPD_ASSERT(std::strcmp(anchor->javaClassName(), kToxicGas) == 0,
		           "ToxicGas registry identity mismatch");
		return spd::findClass(kToxicGas);
	}();
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DM200::zap(): ToxicGas is not registered "
			"(Blob.seed would NPE on a null class)");
	}
	return cls;
}

}  // namespace

// Java's instance initializer (:40-56).
DM200::DM200() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.DM200Sprite";

	HP = HT = 80;
	defenseSkill_ = 12;

	EXP = 9;
	maxLvl = 17;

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

	// Java: HUNTING = new Hunting(); -- replaces Mob's own Hunting instance.
	HUNTING = spd::makeRef<Hunting>(*this);
}

const char* DM200::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 10, 25 ); (:60)
int32_t DM200::damageRoll() {
	return Random::NormalIntRange(10, 25);
}

// Java: return 20; (:65)
int32_t DM200::attackSkill(Char* target) {
	(void)target;
	return 20;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 8); (:70)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. DM200's
// superclass Mob does not override drRoll, so super.drRoll() is Char's.
int32_t DM200::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 8);
}

// Java: (:73-78)
//   // each drop makes future drops 1/3 as likely
//   return super.lootChance() * (float)Math.pow(1/3f,
//       Dungeon.LimitedDrops.DM200_EQUIP.count);
// 1/3f is float division (0.33333334f) widened to double for Math.pow; the
// result is cast back to float. Reproduced exactly.
float DM200::lootChance() {
	return Mob::lootChance() *
	       static_cast<float>(std::pow(
	           static_cast<double>(1.0f / 3.0f),
	           static_cast<double>(Dungeon::LimitedDrops::DM200_EQUIP.count)));
}

// Java: (:80-88)
//   Dungeon.LimitedDrops.DM200_EQUIP.count++;
//   if (loot == Generator.Category.WEAPON) return Generator.randomWeapon(4, true);
//   else return Generator.randomArmor(4);
spd::Ref<items::Item> DM200::createLoot() {
	Dungeon::LimitedDrops::DM200_EQUIP.count++;
	if (lootCategory.has_value() &&
	    *lootCategory == items::Generator::Category::WEAPON) {
		return items::Generator::randomWeapon(4, true);
	}
	return items::Generator::randomArmor(4);
}

// Java: @Override public void storeInBundle(Bundle bundle) (:94-98)
void DM200::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(VENT_COOLDOWN, ventCooldown);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:100-104)
void DM200::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	ventCooldown = bundle.getInt(VENT_COOLDOWN);
}

// Java: @Override protected boolean act() (:106-110)
//   ventCooldown--;
//   return super.act();
bool DM200::act() {
	ventCooldown--;
	return Mob::act();
}

// Java: public void onZapComplete() (:112-115)
void DM200::onZapComplete() {
	zap();
	next();
}

// Java: private void zap() (:117-128)
//   spend( TICK );
//   ventCooldown = 30;
//   Ballistica trajectory = new Ballistica(pos, enemy.pos,
//                                          Ballistica.STOP_TARGET);
//   for (int i : trajectory.subPath(0, trajectory.dist)){
//       GameScene.add(Blob.seed(i, 20, ToxicGas.class));
//   }
//   GameScene.add(Blob.seed(trajectory.collisionPos, 100, ToxicGas.class));
void DM200::zap() {
	// Java's order: spend and arm the cooldown BEFORE reading enemy.pos (the
	// NPE below happens after both side effects in Java too).
	spend(TICK);
	ventCooldown = 30;

	if (enemy == nullptr) {
		// Java NPEs at enemy.pos; refuse instead of dereferencing.
		spd::throwJavaException("NullPointerException",
		                        "DM200::zap(): enemy is null");
	}

	const mechanics::Ballistica trajectory(
		pos, enemy->pos, mechanics::Ballistica::STOP_TARGET);

	for (const int32_t cell : trajectory.subPath(0, trajectory.dist)) {
		addGas(blobs::Blob::seed(cell, 20, toxicGasClass()));
	}

	if (!trajectory.collisionPos.has_value()) {
		// The Ballistica constructor always sets collisionPos; this is a
		// guard against a future change, not a representable state.
		spd::throwJavaException(
			"NullPointerException",
			"DM200::zap(): Ballistica.collisionPos is null");
	}
	addGas(blobs::Blob::seed(*trajectory.collisionPos, 100, toxicGasClass()));
}

// Java: protected boolean canVent(int target) (:130-138)
//   if (ventCooldown > 0) return false;
//   PathFinder.buildDistanceMap(target,
//       BArray.not(Dungeon.level.solid, null),
//       Dungeon.level.distance(pos, target)+1);
//   // vent can go around blocking terrain, but not through it
//   if (PathFinder.distance[pos] == Integer.MAX_VALUE) return false;
//   return true;
bool DM200::canVent(int target) {
	if (ventCooldown > 0) return false;

	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "DM200::canVent(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;

	PathFinder::buildDistanceMap(target, BArray::not_(level.solid),
	                             level.distance(pos, target) + 1);

	// Java indexes distance[pos] unchecked. PathFinder.h's documented policy
	// reads an out-of-range cell as "no such cell", i.e. INT_MAX/unreachable.
	const size_t at = static_cast<size_t>(pos);
	if (at >= PathFinder::distance.size()) return false;
	return PathFinder::distance[at] != INT_MAX;
}

// Java: private class Hunting extends Mob.Hunting (:140-186)
//   public boolean act(boolean enemyInFOV, boolean justAlerted) {
//       if (!enemyInFOV || canAttack(enemy)) {
//           return super.act(enemyInFOV, justAlerted);
//       } else {
//           if (handleRecentAttackers()) return act(true, justAlerted);
//           enemySeen = true;
//           target = enemy.pos;
//           int oldPos = pos;
//           if (distance(enemy) >= 1 && Random.Int(100/distance(enemy)) == 0
//                   && canVent(target)) {
//               if (sprite != null && (sprite.visible || enemy.sprite.visible)) {
//                   sprite.zap( enemy.pos );
//                   return false;
//               } else {
//                   zap();
//                   return true;
//               }
//           } else if (getCloser( target )) {
//               spend( 1 / speed() );
//               return moveSprite( oldPos,  pos );
//           } else if (canVent(target)) {
//               if (sprite != null && (sprite.visible || enemy.sprite.visible)) {
//                   sprite.zap( enemy.pos );
//                   return false;
//               } else {
//                   zap();
//                   return true;
//               }
//           } else {
//               return handleUnreachableTarget(enemyInFOV, justAlerted);
//           }
//       }
//   }
bool DM200::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (!enemyInFOV || dm_.canAttack(dm_.enemy)) {
		return Mob::Hunting::act(enemyInFOV, justAlerted);
	}

	if (handleRecentAttackers()) {
		return act(true, justAlerted);
	}

	dm_.enemySeen = true;
	dm_.target = dm_.enemy->pos;

	const int oldPos = dm_.pos;

	if (dm_.distance(*dm_.enemy) >= 1 &&
	    Random::Int(100 / dm_.distance(*dm_.enemy)) == 0 &&
	    dm_.canVent(dm_.target)) {
		// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible))
		// { sprite.zap(enemy.pos); return false; } else { zap(); return true; }
		// With a null sprite the condition is false and the else branch is
		// exact. A non-null sprite would need CharSprite.visible, which is
		// not ported, so refuse instead of guessing the branch.
		if (dm_.Char::sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"DM200::Hunting::act(): the sprite.zap branch needs "
				"CharSprite, which is not ported (DM200.java:158-160)");
		}
		dm_.zap();
		return true;
	} else if (dm_.getCloser(dm_.target)) {
		dm_.spend(1.0f / dm_.speed());
		return dm_.moveSprite(oldPos, dm_.pos);
	} else if (dm_.canVent(dm_.target)) {
		// Same sprite guard as above (DM200.java:171-174).
		if (dm_.Char::sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"DM200::Hunting::act(): the sprite.zap branch needs "
				"CharSprite, which is not ported (DM200.java:171-174)");
		}
		dm_.zap();
		return true;
	} else {
		// attempt to swap targets if the current one can't be reached or
		// vented at
		return handleUnreachableTarget(enemyInFOV, justAlerted);
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
