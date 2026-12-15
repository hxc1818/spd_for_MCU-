// SPD-MCU -- port of ...actors.mobs.CausticSlime. See CausticSlime.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CausticSlime.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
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

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CausticSlime";

// Java: Buff.affect(enemy, Ooze.class) -- Ooze's own dotted name.
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CausticSlime",
	CausticSlime);

}  // namespace

// Java's instance initializer (:35-39).
CausticSlime::CausticSlime() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.CausticSlimeSprite";

	// Java: properties.add(Property.ACIDIC); -- Char's protected
	// properties_ field is the port's seam (Char.h).
	properties_.add(Char::Property::ACIDIC);
}

const char* CausticSlime::javaClassName() const {
	return kName;
}

// Java: @Override public int attackProc(Char enemy, int damage) (:41-49)
//   if (Random.Int( 2 ) == 0) {
//       Buff.affect( enemy, Ooze.class ).set( Ooze.DURATION );
//       enemy.sprite.burst( 0x000000, 5 );
//   }
//   return super.attackProc( enemy, damage );
int32_t CausticSlime::attackProc(Char* enemy, int32_t damage) {
	if (Random::Int(2) == 0) {
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CausticSlime::attackProc: Buff.affect(null, Ooze) "
				"(CausticSlime.java:44)");
		}
		if (enemy->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"CausticSlime::attackProc: the enemy (%s) has no shared "
				"owner; construct it with spd::makeRef or the class registry",
				enemy->javaClassName());
		}
		const spd::Ref<buffs::Ooze> ooze = buffs::Buff::affect<buffs::Ooze>(
			enemy->shared_from_this(), kOoze);
		ooze->set(buffs::Ooze::DURATION);
		// Java: enemy.sprite.burst( 0x000000, 5 ) -- pure VFX, no headless
		// state to update.
	}

	// super.attackProc: Slime does not override it, so this is Char's.
	return Slime::attackProc(enemy, damage);
}

// Java: @Override public void rollToDropLoot() (:51-62)
//   if (Dungeon.hero.lvl > maxLvl + 2) return;
//   super.rollToDropLoot();
//   int ofs;
//   do {
//       ofs = PathFinder.NEIGHBOURS8[Random.Int(8)];
//   } while (Dungeon.level.solid[pos + ofs] && !Dungeon.level.passable[pos + ofs]);
//   Dungeon.level.drop( new GooBlob(), pos + ofs ).sprite.drop( pos );
//
// C++ SHADOW of the non-virtual Mob::rollToDropLoot() (see the header).
void CausticSlime::rollToDropLoot() {
	// Java (:53): Dungeon.hero.lvl. A null hero is Java's NPE; a
	// heroChar-only stand-in cannot answer Hero-level reads, so only the real
	// Dungeon.hero field is used (same policy as Mob::rollToDropLoot).
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"CausticSlime::rollToDropLoot(): Dungeon.hero is null (Java "
			"NPEs at Dungeon.hero.lvl, CausticSlime.java:53)");
	}
	if (Dungeon::hero->lvl > maxLvl + 2) return;

	// Java: super.rollToDropLoot(); -- Slime does not override it.
	Mob::rollToDropLoot();

	// Java (:57-60): the neighbour draw. The loop condition dereferences
	// Dungeon.level; Java NPEs when it is null.
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"CausticSlime::rollToDropLoot(): Dungeon.level is null (Java "
			"NPEs at Dungeon.level.solid, CausticSlime.java:60)");
	}
	levels::Level& level = *Dungeon::level;
	int32_t ofs;
	do {
		ofs = spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8[
			static_cast<size_t>(Random::Int(8))];
	} while (level.solid[static_cast<size_t>(pos + ofs)] &&
	         !level.passable[static_cast<size_t>(pos + ofs)]);

	// Java (:61): Dungeon.level.drop( new GooBlob(), pos + ofs ).sprite.drop( pos );
	// The exact boundary is `new GooBlob()`: items.quest.GooBlob is unported,
	// Dungeon::drop is a loud stub (Heap is unported) and Heap.sprite.drop is
	// pure VFX. Refuse instead of silently skipping the drop.
	spd::throwJavaException(
		"UnsupportedOperationException",
		"CausticSlime::rollToDropLoot(): the GooBlob drop is not implemented "
		"yet: it needs items.quest.GooBlob, Heap and Dungeon.level.drop "
		"(Heap.sprite.drop is VFX), which are not ported "
		"(CausticSlime.java:61)");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
