// SPD-MCU -- port of ...items.weapon.enchantments, shared proc support.
// EnchantmentProc.h owns the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

namespace {

// Java's genericProcChanceMultiplier reads these buffs (Weapon.java:548-579).
// None has a C++ port in this tree; the dotted names are the guard.
const char* const kMultiplierBuffs[] = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk",
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade$"
	"RunicSlashTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Smite$"
	"SmiteTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$DirectedPowerTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SpiritBladesTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"StrikingWaveTracker",
};

}  // namespace

float enchantProcChanceMultiplier(actors::Char& attacker) {
	for (const char* const name : kMultiplierBuffs) {
		if (attacker.buff(name) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"enchantProcChanceMultiplier: %s is not ported "
				"(Weapon.Enchantment.genericProcChanceMultiplier, "
				"Weapon.java:548-579)",
				name);
		}
	}
	// RingOfArcana is a ring, not a buff: no ring instance exists in this
	// build, so enchantPowerMultiplier() has no source and contributes 1f.
	return 1.0f;
}

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"refOf: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
