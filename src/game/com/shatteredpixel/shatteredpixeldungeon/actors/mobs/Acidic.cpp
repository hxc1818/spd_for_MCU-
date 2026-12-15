// SPD-MCU -- port of ...actors.mobs.Acidic. See Acidic.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Acidic.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/generated_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Acidic";

// Java: Buff.affect(enemy, Ooze.class) -- Ooze's own dotted name.
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Acidic", Acidic);

// Ooze is named here only as a string (Buff::affect takes the dotted name)
// and through its compile-time DURATION, so this TU would otherwise reference
// no out-of-line Ooze symbol. A static library then drops Ooze.cpp.obj and its
// SPD_REGISTER_CLASS initializer never runs, which is exactly the
// ClassNotFoundException the registry lookup throws. This never-called thunk
// supplies the missing reference: constructing an Ooze names its constructor.
// The volatile reads in attackProc()/defenseProc() stop the optimiser from
// discarding it -- [[maybe_unused]] alone, or even `(void)kLinkOoze`, is
// dropped at -O2 (GrippingTrap.cpp's kLinkCripple, verified with clang -O2).
spd::Ref<buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<buffs::Ooze>();
};

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A null enemy is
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
			"Acidic: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char> (Acidic.java:44)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

}  // namespace

// Java's instance initializer (:34-41). Java's single `loot` Object switches
// from Scorpio's Generator.Category.POTION to PotionOfExperience.class; the
// port has typed slots, so the category slot is cleared to keep exactly one
// form (Mob::createLoot refuses two).
Acidic::Acidic() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.AcidicSprite";

	properties_.add(Char::Property::ACIDIC);

	lootCategory.reset();
	loot = kPotionOfExperience;
	lootChance_ = 1.0f;
}

const char* Acidic::javaClassName() const {
	return kName;
}

// Java: @Override public int attackProc(Char enemy, int damage) (:43-46)
//   Buff.affect(enemy, Ooze.class).set( Ooze.DURATION );
//   return super.attackProc(enemy, damage);
int32_t Acidic::attackProc(Char* enemy, int32_t damage) {
	buffs::Buff::affect<buffs::Ooze>(refOf(enemy), kOoze)
		->set(buffs::Ooze::DURATION);
	// Linker anchor, not a call: see kLinkOoze.
	(void)kLinkOoze;

	// super.attackProc is Scorpio's (which procs Cripple, then Char's).
	return Scorpio::attackProc(enemy, damage);
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:49-54)
//   if (Dungeon.level.adjacent(pos, enemy.pos)){
//       Buff.affect(enemy, Ooze.class).set( Ooze.DURATION );
//   }
//   return super.defenseProc( enemy, damage );
int32_t Acidic::defenseProc(Char* enemy, int32_t damage) {
	if (!Dungeon::level) {
		// Java NPEs at Dungeon.level.adjacent; refuse instead of UB.
		spd::throwJavaException(
			"NullPointerException",
			"Acidic::defenseProc(): Dungeon.level is null (Acidic.java:50)");
	}
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos; refuse instead of UB.
		spd::throwJavaException(
			"NullPointerException",
			"Acidic::defenseProc(): enemy is null (Acidic.java:50)");
	}

	if (Dungeon::level->adjacent(pos, enemy->pos)) {
		buffs::Buff::affect<buffs::Ooze>(refOf(enemy), kOoze)
			->set(buffs::Ooze::DURATION);
		// Linker anchor, not a call: see kLinkOoze.
		(void)kLinkOoze;
	}

	// super.defenseProc: Scorpio does not override it, so this is Mob's.
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public Item createLoot() (:57-59)
//   return new PotionOfExperience();
spd::Ref<items::Item> Acidic::createLoot() {
	return spd::makeRef<items::potions::PotionOfExperience>();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
