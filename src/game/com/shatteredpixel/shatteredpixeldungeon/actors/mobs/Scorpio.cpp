// SPD-MCU -- port of ...actors.mobs.Scorpio. See Scorpio.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Scorpio.h"

#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio";

// The buffs/items the Java bodies name: Buff::prolong takes the dotted class
// name in the registry-based port.
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kPotionOfStrength =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio",
	Scorpio);

// Cripple is named here only as a string (Buff::prolong takes the dotted name)
// and through its compile-time DURATION, so this TU would otherwise reference
// no out-of-line Cripple symbol. A static library then drops Cripple.cpp.obj
// and its SPD_REGISTER_CLASS initializer never runs, which is exactly the
// ClassNotFoundException the registry lookup throws. This never-called thunk
// supplies the missing reference: constructing a Cripple names its constructor.
// The volatile read in attackProc() stops the optimiser from discarding it --
// [[maybe_unused]] alone, or even `(void)kLinkCripple`, is dropped at -O2
// (GrippingTrap.cpp's kLinkCripple, verified with clang -O2).
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory in Buff.h refuses it with a
// NullPointerException, exactly where Java NPE'd); a char without a shared
// owner cannot yield a Ref (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Shaman/Warlock convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Scorpio::attackProc: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char> (Scorpio.java:82)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// Java's Reflection.newInstance over a Generator.Category class list. The
// registry is the -fno-rtti replacement; an unported class refuses loudly
// instead of being silently skipped (Generator::instantiateSelected's policy).
spd::Ref<items::Item> instantiateItem(const char* javaClassName) {
	spd::Class* const cls = spd::findClass(javaClassName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Scorpio::createLoot(): the selected potion %s is not ported yet "
			"(Scorpio.java:114)",
			javaClassName);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Scorpio::createLoot(): registry factory for %s returned null",
			javaClassName);
	}
	if (std::strcmp(raw->javaClassName(), javaClassName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Scorpio::createLoot(): registry entry %s constructed %s",
			javaClassName, raw->javaClassName());
	}
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

}  // namespace

// Java's instance initializer (:41-55).
Scorpio::Scorpio() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ScorpioSprite";

	HP = HT = 110;
	defenseSkill_ = 24;
	// Java: viewDistance = Light.DISTANCE; -- Light.h is delivered by Wave 22A.
	viewDistance = buffs::Light::DISTANCE;

	EXP = 14;
	maxLvl = 27;

	// Java: loot = Generator.Category.POTION;
	lootCategory = items::Generator::Category::POTION;
	lootChance_ = 0.5f;

	properties_.add(Char::Property::DEMONIC);
}

const char* Scorpio::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 30, 40 ); (:59)
int32_t Scorpio::damageRoll() {
	return Random::NormalIntRange(30, 40);
}

// Java: return 36; (:64)
int32_t Scorpio::attackSkill(Char* target) {
	(void)target;
	return 36;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 16); (:69)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. Mob does
// not override drRoll(), so super.drRoll() is Char's.
int32_t Scorpio::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 16);
}

// Java: @Override protected boolean canAttack( Char enemy ) (:73-76)
//   return !Dungeon.level.adjacent( pos, enemy.pos )
//           && (super.canAttack(enemy)
//               || new Ballistica( pos, enemy.pos, Ballistica.PROJECTILE)
//                      .collisionPos == enemy.pos);
bool Scorpio::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos; refuse instead of UB.
		spd::throwJavaException(
			"NullPointerException",
			"Scorpio::canAttack(): enemy is null (Scorpio.java:74)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Scorpio::canAttack(): Dungeon.level is null (Scorpio.java:74)");
	}

	// Java's && short-circuits: adjacent enemies are never attacked.
	if (Dungeon::level->adjacent(pos, enemy->pos)) {
		return false;
	}

	if (Mob::canAttack(enemy)) {
		return true;
	}

	const mechanics::Ballistica bolt(
		pos, enemy->pos, mechanics::Ballistica::PROJECTILE);
	// Java unboxes the nullable Integer collisionPos; the constructor always
	// assigns one, so an empty optional is a port invariant violation.
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Scorpio::canAttack(): Ballistica.collisionPos is null "
			"(Scorpio.java:75 unboxes it)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:79-86)
//   damage = super.attackProc( enemy, damage );
//   if (Random.Int( 2 ) == 0) {
//       Buff.prolong( enemy, Cripple.class, Cripple.DURATION );
//   }
//   return damage;
int32_t Scorpio::attackProc(Char* enemy, int32_t damage) {
	// Mob does not override attackProc(), so super.attackProc() is Char's.
	damage = Mob::attackProc(enemy, damage);

	if (Random::Int(2) == 0) {
		buffs::Buff::prolong<buffs::Cripple>(refOf(enemy), kCripple,
		                                    buffs::Cripple::DURATION);
		// Linker anchor, not a call: see kLinkCripple. The volatile load is
		// what keeps Cripple.cpp.obj (and its registration) in the link.
		(void)kLinkCripple;
	}

	return damage;
}

// Java: @Override protected boolean getCloser( int target ) (:89-95)
//   if (state == HUNTING) {
//       return enemySeen && getFurther( target );
//   } else {
//       return super.getCloser( target );
//   }
//
// C++ SHADOW: see Scorpio.h.
bool Scorpio::getCloser(int target) {
	if (state == HUNTING) {
		// Java's && short-circuits: getFurther() is skipped when the enemy
		// was not seen.
		return enemySeen && getFurther(target);
	}
	return Mob::getCloser(target);
}

// Java: @Override public void aggro( Char ch ) (:98-105)
//   // cannot be aggroed to something it can't see
//   // skip this check if FOV isn't initialized
//   if (ch == null || fieldOfView == null
//           || fieldOfView.length != Dungeon.level.length()
//           || fieldOfView[ch.pos]) {
//       super.aggro(ch);
//   }
//
// C++ SHADOW: see Scorpio.h.
void Scorpio::aggro(Char* ch) {
	// Java's || short-circuits, so the null cases never touch the arrays.
	if (ch == nullptr || fieldOfView.empty()) {
		Mob::aggro(ch);
		return;
	}

	if (!Dungeon::level) {
		// Java NPEs at Dungeon.level.length (Scorpio.java:102).
		spd::throwJavaException(
			"NullPointerException",
			"Scorpio::aggro(): Dungeon.level is null (Scorpio.java:102)");
	}

	if (fieldOfView.size() !=
	    static_cast<size_t>(Dungeon::level->length())) {
		Mob::aggro(ch);
		return;
	}

	// Java indexes unchecked and throws AIOOBE for a stale position.
	if (ch->pos < 0 ||
	    static_cast<size_t>(ch->pos) >= fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Scorpio::aggro(): ch.pos %d is outside fieldOfView[%d] "
			"(Scorpio.java:102)",
			ch->pos, static_cast<int>(fieldOfView.size()));
	}

	if (fieldOfView[static_cast<size_t>(ch->pos)] != 0) {
		Mob::aggro(ch);
	}
}

// Java: @Override public Item createLoot() (:108-115)
//   Class<?extends Potion> loot;
//   do {
//       loot = (Class<? extends Potion>) Random.oneOf(Generator.Category.POTION.classes);
//   } while (loot == PotionOfHealing.class || loot == PotionOfStrength.class);
//   return Reflection.newInstance(loot);
spd::Ref<items::Item> Scorpio::createLoot() {
	const std::vector<const char*>& classes =
		items::Generator::info(items::Generator::Category::POTION).classes;

	const char* lootClass = nullptr;
	do {
		const char* const* const chosen = Random::element(classes);
		if (chosen == nullptr) {
			// Java's Random.oneOf throws on an empty array; the POTION table is
			// never empty.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Scorpio::createLoot(): Generator.Category.POTION.classes "
				"is empty (Scorpio.java:111)");
		}
		lootClass = *chosen;
	} while (std::strcmp(lootClass, kPotionOfHealing) == 0 ||
	         std::strcmp(lootClass, kPotionOfStrength) == 0);

	return instantiateItem(lootClass);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
