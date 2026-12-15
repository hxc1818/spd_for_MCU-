// SPD-MCU -- port of ...actors.mobs.RotLasher. See RotLasher.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotLasher.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher";

// The classes RotLasher.java names by class literal. -fno-rtti identifies
// them by dotted name; the string is the same whether or not the class is
// ported, so the checks keep working as ports land.
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher",
	RotLasher);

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

// Static-archive anchors. Each class below is named only by a dotted string
// (immunities, damage-source checks) or through a template (Buff::affect), so
// this TU would reference no out-of-line symbol of it and the linker could
// drop its object file -- and with it SPD_REGISTER_CLASS. Constructing one in
// a never-called thunk supplies the missing reference; the volatile reads in
// the functions below keep the thunks alive (GrippingTrap's kLinkCripple
// pattern).
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};
spd::Ref<blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<blobs::ToxicGas>();
};

}  // namespace

// Java's instance initializer (:39-55) plus the immunity block (:121-123).
RotLasher::RotLasher() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.RotLasherSprite";

	HP = HT = 80;
	defenseSkill_ = 0;

	EXP = 1;

	// Java's single `loot` Object is the Generator.Category form here (Mob.h
	// splits it into typed slots).
	lootCategory = items::Generator::Category::SEED;
	lootChance_ = 0.75f;

	// Java: state = WANDERING = new Waiting();
	WANDERING = spd::makeRef<Waiting>(*this);
	state = WANDERING;
	viewDistance = 1;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::MINIBOSS);

	// Java: immunities.add( ToxicGas.class ); (:121-123)
	immunities.add(spd::String(kToxicGas));
	(void)kLinkToxicGas;
}

// Out-of-line so the RotLasher-to-Mob reference conversion sees a complete
// RotLasher (Thief's nested states do the same).
RotLasher::Waiting::Waiting(RotLasher& lasher)
	: Mob::Wandering(lasher), lasher_(lasher) {}

const char* RotLasher::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:57-64)
bool RotLasher::act() {
	// Java's && short-circuits: Dungeon.level.adjacent is read only when an
	// enemy exists.
	if (HP < HT) {
		const bool enemyAdjacent =
			enemy != nullptr &&
			levelOrThrow("RotLasher::act()").adjacent(pos, enemy->pos);
		if (enemy == nullptr || !enemyAdjacent) {
			// Java: sprite.showStatusWithIcon(CharSprite.POSITIVE,
			//     Integer.toString(Math.min(5, HT - HP)),
			//     FloatingText.HEALING); (:60)
			// CharSprite and FloatingText are unported: the headless sprite is
			// null, and a real one refuses loudly. Mob::sprite() hides Char's
			// field, so it is read through the Char base.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod("RotLasher::act()",
				               "CharSprite::showStatusWithIcon and "
				               "FloatingText.HEALING (RotLasher.java:60)");
			}
			HP = spd::Math::min(HT, HP + 5);
		}
	}
	return Mob::act();
}

// Java: @Override public void damage(int dmg, Object src) (:66-74)
void RotLasher::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)kLinkBurning;
	if (src.isInstanceOf(kBurning)) {
		destroy();
		// Java: sprite.die(); (:70) -- a visual only. The headless sprite is
		// null; a real one refuses loudly.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod("RotLasher::damage()", "CharSprite::die "
			               "(RotLasher.java:70)");
		}
	} else {
		Mob::damage(dmg, src);
	}
}

// Java: @Override public boolean attack(Char enemy, float dmgMulti,
// float dmgBonus, float accMulti) (:76-82)
// C++ SHADOW, NOT AN OVERRIDE: Char.h declares attack() non-virtual, so a
// Char/Mob-typed call binds the base and skips the quest-score penalty.
bool RotLasher::attack(Char* enemy, float dmgMulti, float dmgBonus,
                       float accMulti) {
	// Java compares object identity with Dungeon.hero. heroChar() is the
	// Mob-level readable view (Mob.h's hero seam).
	if (enemy == Dungeon::heroChar()) {
		if (Statistics::questScores.size() <= 1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"RotLasher::attack(): questScores has no index 1 "
				"(RotLasher.java:79)");
		}
		Statistics::questScores[1] -= 100;
	}
	return Char::attack(enemy, dmgMulti, dmgBonus, accMulti);
}

// Java: @Override public int attackProc(Char enemy, int damage) (:84-89)
//   damage = super.attackProc( enemy, damage );
//   Buff.affect( enemy, Cripple.class, 2f );
//   return super.attackProc(enemy, damage);
// The second super call is Java's own oddity and is reproduced verbatim.
int32_t RotLasher::attackProc(Char* enemy, int32_t damage) {
	(void)kLinkCripple;
	damage = Mob::attackProc(enemy, damage);

	// Java's Buff.affect would NPE on a null enemy (RotLasher.java:87).
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RotLasher::attackProc(): enemy is null (Java NPE'd in "
			"Buff.affect, RotLasher.java:87)");
	}
	if (enemy->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"RotLasher::attackProc(): %s has no shared owner, so "
			"Buff::affect cannot take a Ref<Char> (RotLasher.java:87)",
			enemy->javaClassName());
	}
	buffs::Buff::affect<buffs::Cripple>(enemy->shared_from_this(), kCripple,
	                                   2.0f);

	return Mob::attackProc(enemy, damage);
}

// Java: @Override public boolean reset() (:91-94) -- return true.
bool RotLasher::reset() {
	return true;
}

// Java: @Override protected boolean getCloser(int target) (:96-99) -- false.
// C++ SHADOW of the non-virtual Mob::getCloser (see RotLasher.h).
bool RotLasher::getCloser(int target) {
	(void)target;
	return false;
}

// Java: @Override protected boolean getFurther(int target) (:101-104) -- false.
// C++ SHADOW of the non-virtual Mob::getFurther.
bool RotLasher::getFurther(int target) {
	(void)target;
	return false;
}

// Java: return Random.NormalIntRange(10, 20); (:108)
int32_t RotLasher::damageRoll() {
	return Random::NormalIntRange(10, 20);
}

// Java: return 25; (:113)
int32_t RotLasher::attackSkill(Char* target) {
	(void)target;
	return 25;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 8); (:118)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. Mob does not override
// drRoll(), so super.drRoll() is Char's.
int32_t RotLasher::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 8);
}

// Java: private class Waiting extends Mob.Wandering (:125-132)
//   @Override protected boolean noticeEnemy() {
//       spend(TICK);
//       return super.noticeEnemy();
//   }
bool RotLasher::Waiting::noticeEnemy() {
	lasher_.spend(Actor::TICK);
	return Mob::Wandering::noticeEnemy();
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
void RotLasher::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"RotLasher::throwItems(): Dungeon.level is null (Java NPEs at "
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
	unportedMethod("RotLasher::throwItems()",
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
