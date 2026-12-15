// SPD-MCU -- port of ...actors.mobs.RotHeart. See RotHeart.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotHeart.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotLasher.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotHeart";

// The classes RotHeart.java names by class literal. -fno-rtti identifies them
// by dotted name; the string is the same whether or not the class is ported,
// so the checks keep working as ports land.
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kRotLasher =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotHeart", RotHeart);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences. Java throws NullPointerException;
// the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Static-archive anchors (GrippingTrap's kLinkCripple pattern): these classes
// are named only by dotted strings or reached through the class registry, so
// without an out-of-line reference the linker could drop their object files
// and SPD_REGISTER_CLASS. The volatile reads below keep the thunks alive.
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<blobs::ToxicGas>();
};
spd::Ref<RotLasher> (*volatile const kLinkRotLasher)() = []() {
	return spd::makeRef<RotLasher>();
};

}  // namespace

// Java's instance initializer (:39-52) plus the immunity block (:136-138).
RotHeart::RotHeart() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.RotHeartSprite";

	HP = HT = 80;
	defenseSkill_ = 0;

	EXP = 4;

	state = PASSIVE;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::MINIBOSS);
	properties_.add(Char::Property::STATIC);

	// Java: immunities.add( ToxicGas.class ); (:136-138)
	immunities.add(spd::String(kToxicGas));
	(void)kLinkToxicGas;
}

const char* RotHeart::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:54-58)
bool RotHeart::act() {
	alerted = false;
	return Mob::act();
}

// Java: @Override public void damage(int dmg, Object src) (:60-69)
void RotHeart::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)kLinkBurning;
	if (src.isInstanceOf(kBurning)) {
		destroy();
		// Java: sprite.die(); (:65) -- a visual only. The headless sprite is
		// null; a real one refuses loudly.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod("RotHeart::damage()",
			               "CharSprite::die (RotHeart.java:65)");
		}
	} else {
		Mob::damage(dmg, src);
	}
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:71-84)
int32_t RotHeart::defenseProc(Char* enemy, int32_t damage) {
	levels::Level& level = levelOrThrow("RotHeart::defenseProc()");

	// rot heart spreads less gas in enclosed spaces
	int32_t openNearby = 0;
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int32_t cell = pos + i;
		if (cell < 0 ||
		    static_cast<std::size_t>(cell) >= level.solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"RotHeart::defenseProc(): solid[%d] outside the %d-cell "
				"level (RotHeart.java:76)",
				cell, static_cast<int>(level.solid.size()));
		}
		if (level.solid[static_cast<std::size_t>(cell)] == 0) {
			openNearby++;
		}
	}

	// Java: GameScene.add(Blob.seed(pos, 5 + 3*openNearby, ToxicGas.class));
	const spd::Class* const toxicGasClass = spd::findClass(kToxicGas);
	if (toxicGasClass == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"RotHeart::defenseProc(): ToxicGas is not registered");
	}
	const spd::Ref<blobs::Blob> gas =
		blobs::Blob::seed(pos, 5 + 3 * openNearby, toxicGasClass);
	if (!gas) {
		// Java's GameScene.add(null) would NPE at Actor.add.
		spd::throwJavaException(
			"NullPointerException",
			"RotHeart::defenseProc(): Blob.seed returned null "
			"(RotHeart.java:81)");
	}
	// Java: GameScene.add(Blob) is Actor.add(gas) plus the blob sprite.
	Actor::add(gas);
	// Linker anchor, not a call: see kLinkToxicGas.
	(void)kLinkToxicGas;
	if (scenes::GameScene::scene != nullptr) {
		unportedMethod("RotHeart::defenseProc()",
		               "GameScene::addBlobSprite (RotHeart.java:81)");
	}

	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public void beckon(int cell) (:86-89) -- //do nothing.
// C++ SHADOW, NOT AN OVERRIDE: frozen Mob.h declares beckon() non-virtual.
void RotHeart::beckon(int32_t cell) {
	(void)cell;
}

// Java: @Override protected boolean getCloser(int target) (:91-94) -- false.
// C++ SHADOW of the non-virtual Mob::getCloser (see RotHeart.h).
bool RotHeart::getCloser(int target) {
	(void)target;
	return false;
}

// Java: @Override public void destroy() (:96-106)
void RotHeart::destroy() {
	Mob::destroy();

	// Java: Bestiary.skipCountingEncounters = true; (:99)
	// Bestiary is unported, so the flag is skipped. The loop it brackets is
	// gameplay and is ported exactly.
	(void)kLinkRotLasher;
	levels::Level& level = levelOrThrow("RotHeart::destroy()");
	// Java iterates a snapshot: toArray(new Mob[mobs.size()]).
	const spd::ArrayList<spd::Ref<Mob>> snapshot = level.mobs.toArray();
	for (const spd::Ref<Mob>& mob : snapshot) {
		// Java: mob instanceof RotLasher. RotLasher has no subclasses, so
		// the exact dotted name is the -fno-rtti equivalent.
		if (std::strcmp(mob->javaClassName(), kRotLasher) == 0) {
			mob->die();
		}
	}
	// Java: Bestiary.skipCountingEncounters = false; (:105)
}

// Java: @Override public void die(Object cause) (:108-114)
//   super.die(cause);
//   Dungeon.level.drop( new Rotberry.Seed(), pos ).sprite.drop();
//   Statistics.questScores[1] += 2000;
void RotHeart::die() {
	Mob::die();

	// The Rotberry seed has no port (no plants/Rotberry.h) and
	// Dungeon.level.drop is a loud stub. Java adds the quest score after the
	// drop, so the score is not applied before this refusal.
	unportedMethod(
		"RotHeart::die()",
		"plants.Rotberry$Seed, Dungeon.level.drop and Heap.sprite.drop "
		"(RotHeart.java:111); Statistics.questScores[1] += 2000 is ported "
		"but Java applies it after the drop (RotHeart.java:113)");
}

// Java: @Override public boolean reset() (:116-119) -- return true.
bool RotHeart::reset() {
	return true;
}

// Java: @Override public int damageRoll() (:121-124) -- return 0.
int32_t RotHeart::damageRoll() {
	return 0;
}

// Java: @Override public int attackSkill(Char target) (:126-129) -- return 0.
int32_t RotHeart::attackSkill(Char* target) {
	(void)target;
	return 0;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 5); (:133)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. Mob does not override
// drRoll(), so super.drRoll() is Char's.
int32_t RotHeart::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 5);
}

// Java: Char.throwItems() (:211-226), called from Char::act() because this mob
// is IMMOVABLE. Java:
//   Heap heap = Dungeon.level.heaps.get(pos);
//   if (heap != null && heap.type == Heap.Type.HEAP
//           && !(heap.peek() instanceof Tengu.BombAbility.BombItem)
//           && !(heap.peek() instanceof Tengu.ShockerAbility.ShockerItem)) {
//       ... Dungeon.level.drop(heap.pickUp(), Random.element(candidates))
//               .sprite.drop(pos);
//   }
// The representable state is "no heap on the cell" (Java does nothing) and it
// is passed through. A HEAP-typed heap would end in Level::drop, a loud stub,
// so it refuses; Tengu's two item exclusions are unported and cannot exist
// here, so the refusal is exact for this build. (Same seam as DemonSpawner.)
void RotHeart::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"RotHeart::throwItems(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.heaps, Char.java:212)");
	}
	const spd::Ref<items::Heap>* const found =
		Dungeon::level->heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	unportedMethod("RotHeart::throwItems()",
	               "Dungeon.level.drop and Heap.sprite.drop "
	               "(Char.java:219-224); Tengu's BombItem/ShockerItem "
	               "exclusions are unported too");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
