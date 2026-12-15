// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments, shared proc support (SPN v4.0.3).
//
// Java's Weapon.Enchantment.procChanceMultiplier() delegates to
// genericProcChanceMultiplier(), which multiplies the proc chance by
// RingOfArcana, Berserk, RunicBlade, Smite, ElementalStrike and Talent.
// Weapon.cpp's port of that static is a loud stub (it cannot name any of
// those classes yet), and the enchantment subclasses must not edit Weapon.
//
// This helper is the headless subset of that method: none of the multiplier
// sources is ported in this tree, so no attacker this build constructs can
// carry a contribution and the result is exactly 1f -- the same "no source ->
// factor 1" reasoning Char::resist() documents for RingOfElements. The
// buff-based sources are still guarded by dotted class name: if a save ever
// restores one of them onto an attacker, refuse loudly instead of silently
// dropping its multiplier.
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
