// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments, shared proc support (SPN v4.0.3).
//
// Java's Weapon.Enchantment.procChanceMultiplier() delegates to
// genericProcChanceMultiplier(), which multiplies the proc chance by
// RingOfArcana, Berserk, RunicBlade, Smite, ElementalStrike and Talent.
// Weapon.cpp ports that static in full, and the enchantment subclasses must
// not edit Weapon, so this helper forwards to it.
//
// The function stays as the enchantment batch's shared entry point because
// the existing enchantment tests call it; it is exactly
// Weapon.Enchantment.genericProcChanceMultiplier().
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

// The headless Weapon.Enchantment.procChanceMultiplier(): Java's generic
// multiplier with every unported source at its no-source value (1f).
float enchantProcChanceMultiplier(actors::Char& attacker);

// Java passes `this`/target Chars straight to Buff.affect; the port's buff
// factories take a Ref<Char> because Char is Ref-owned (Buff.h). A Char with no
// shared owner cannot yield one, so refuse first -- the WeakeningTrap
// convention.
spd::Ref<actors::Char> refOf(actors::Char& ch);

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
