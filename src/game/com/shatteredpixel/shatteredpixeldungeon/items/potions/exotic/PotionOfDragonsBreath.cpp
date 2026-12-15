// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfDragonsBreath (SPN v4.0.3), implementation. PotionOfDragonsBreath.h
// owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDragonsBreath.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDragonsBreath";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

// Fire, Burning and Cripple are reached only through the registry
// (Blob::seed / Buff::affect / Buff::prolong) and templates, so these
// never-invoked thunks keep their translation units (and registrations) in a
// static archive. The volatile reads in breathe() stop the optimiser from
// dropping them (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};

// Java dereferences Dungeon.level directly (PotionOfDragonsBreath.java:116).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags,
            int32_t cell, const char* what, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: %s cell %d, length %d", where, what, cell,
			static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(cell)] != 0;
}

// Java indexes int[] unchecked; same policy as flagAt.
int32_t tileAt(const std::vector<int32_t>& map, int32_t cell,
               const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: map cell %d, length %d", where, cell,
			static_cast<int>(map.size()));
	}
	return map[static_cast<size_t>(cell)];
}

// Buff factories take a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so the Buff statics cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java: GameScene.add( Blob.seed( cell, amount, Fire.class ) );
void seedFire(int32_t cell, int32_t amount, const spd::Class* fireClass,
              const char* where) {
	const spd::Ref<actors::blobs::Blob> fire =
		actors::blobs::Blob::seed(cell, amount, fireClass);
	if (!fire) {
		spd::throwJavaException(
			"NullPointerException", "%s: Blob.seed returned null", where);
	}
	actors::Actor::add(fire);
}

}  // namespace

// Java (:60).
bool PotionOfDragonsBreath::identifiedByUse = false;

// Java (:63-73).
void PotionOfDragonsBreath::drink(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfDragonsBreath::drink: hero is null (Java NPE'd at "
			"hero.belongings, PotionOfDragonsBreath.java:68)");
	}

	if (!isKnown()) {
		// Java (:68-70).
		identify(true);
		curItem = detach(&hero->belongings.backpack);
		identifiedByUse = true;
	} else {
		// Java (:71).
		identifiedByUse = false;
	}

	// Java (:72): GameScene.selectCell(targeter); -- the cell selector is
	// unported. breathe() is the targeter's callback body.
	unportedMethod("PotionOfDragonsBreath::drink",
	               "GameScene.selectCell, CellSelector and ItemSprite");
}

// Java (:110-190): the targeter's onSelect(Integer cell) with a non-null
// cell, after the sprite/audio prelude. MagicMissile and the outer-ray VFX
// are rendering only and skipped; the callback body runs synchronously.
void PotionOfDragonsBreath::breathe(actors::hero::Hero& hero, int32_t cell) {
	levels::Level& level =
		requireLevel("PotionOfDragonsBreath::breathe");
	const char* const where = "PotionOfDragonsBreath::breathe";

	// Java (:135): final Ballistica bolt = new Ballistica(curUser.pos, cell,
	// Ballistica.WONT_STOP);
	mechanics::Ballistica bolt(hero.pos, cell,
	                          mechanics::Ballistica::WONT_STOP);
	if (!bolt.sourcePos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Ballistica.sourcePos is null (Java unboxed it)",
			where);
	}
	const int32_t source = *bolt.sourcePos;

	const int32_t maxDist = 6;
	const int32_t dist = std::min(bolt.dist, maxDist);
	// Java (:140-146) casts a MagicMissile to bolt.path.get(dist / 2) --
	// VFX only.
	(void)dist;

	// Java (:138): final ConeAOE cone = new ConeAOE( bolt, 6, 60,
	// Ballistica.STOP_SOLID | Ballistica.STOP_TARGET |
	// Ballistica.IGNORE_SOFT_SOLID );
	const mechanics::ConeAOE cone(
		bolt, 6.0f, 60.0f,
		mechanics::Ballistica::STOP_SOLID |
			mechanics::Ballistica::STOP_TARGET |
			mechanics::Ballistica::IGNORE_SOFT_SOLID);

	// Java (:142-149): one MagicMissile per outer ray -- VFX only.

	const spd::Class* const fireClass = spd::findClass(kFire);
	if (fireClass == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under \"%s\"", where, kFire);
	}
	// Linker anchors, not calls: see kLinkFire. Read unconditionally so the
	// optimiser keeps all three thunks even when the cone hits no char.
	(void)kLinkFire;
	(void)kLinkBurning;
	(void)kLinkCripple;

	// Java (:152-183): the MagicMissile callback body.
	spd::ArrayList<int32_t> adjacentCells;
	for (const int32_t c : cone.cells) {
		// Java (:158-159): ignore the caster cell.
		if (c == source) {
			continue;
		}

		// Java (:161-164): knock doors open.
		if (tileAt(level.map, c, where) == levels::Terrain::DOOR) {
			levels::Level::set(c, levels::Terrain::OPEN_DOOR);
			scenes::GameScene::updateMap(c);
		}

		// Java (:166-172): only ignite cells directly near the caster if
		// they are flammable; collect the rest for the second pass.
		if (level.adjacent(source, c) &&
		    !flagAt(level.flamable, c, "flamable", where)) {
			adjacentCells.add(c);
		} else {
			seedFire(c, 5, fireClass, where);
		}

		// Java (:174-179): Buff.affect(ch, Burning.class).reignite(ch);
		// Buff.prolong(ch, Cripple.class, 5f);
		actors::Char* const ch = actors::Actor::findChar(c);
		if (ch != nullptr) {
			actors::buffs::Buff::affect<actors::buffs::Burning>(
				refOf(*ch, where), kBurning)
				->reignite(*ch);
			actors::buffs::Buff::prolong<actors::buffs::Cripple>(
				refOf(*ch, where), kCripple, 5.0f);
		}
	}

	// Java (:181-194): ignite flammable side-neighbours of short-range cells
	// that are further from the source, so barricades/bookshelves catch.
	for (const int32_t c : adjacentCells) {
		for (const int32_t i :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS4) {
			const int32_t neighbor = c + i;
			if (level.trueDistance(neighbor, source) >
				    level.trueDistance(c, source) &&
			    flagAt(level.flamable, neighbor, "flamable", where) &&
			    actors::blobs::Blob::volumeAt(neighbor, fireClass) == 0) {
				seedFire(neighbor, 5, fireClass, where);
			}
		}
	}

	// Java (:187): curUser.spendAndNext(1f);
	hero.spendAndNext(1.0f);

	if (!anonymous) {
		// Java (:189): Catalog.countUse( PotionOfDragonsBreath.class ) --
		// Catalog is unported (journal/statistics only).
		// Java (:190-192): if (Random.Float() < talentChance)
		// Talent.onPotionUsed(curUser, curUser.pos, talentFactor);
		if (spd::game::com::watabou::utils::Random::Float() < talentChance) {
			actors::hero::talent::onPotionUsed(hero, hero.pos,
			                                  talentFactor);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfDragonsBreath::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfDragonsBreath::staticMessageClass() {
	static const messages::MessageClass kPotionOfDragonsBreathClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfDragonsBreathClass;
}

const messages::MessageClass* PotionOfDragonsBreath::messageClass() const {
	return staticMessageClass();
}

bool PotionOfDragonsBreath::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfDragonsBreath = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDragonsBreath",
	PotionOfDragonsBreath);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
