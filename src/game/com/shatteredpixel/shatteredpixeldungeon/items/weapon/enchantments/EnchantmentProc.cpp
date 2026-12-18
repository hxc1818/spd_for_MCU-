// SPD-MCU -- port of ...items.weapon.enchantments, shared proc support.
// EnchantmentProc.h owns the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

// The enchantment batch's shared entry point: Java's
// Weapon.Enchantment.genericProcChanceMultiplier().
float enchantProcChanceMultiplier(actors::Char& attacker) {
	return Weapon::Enchantment::genericProcChanceMultiplier(attacker);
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
