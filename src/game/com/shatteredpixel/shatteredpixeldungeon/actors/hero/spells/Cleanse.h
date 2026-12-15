// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Cleanse (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Cleanse.java (115 lines)
//
// PORTED:
//   * INSTANCE, icon() (:48-51), chargeUse() = 2 (:53-56), desc() (:58-63)
//     and canCast()'s talent gate (:65-68);
//   * onCast() (:70-113): the affected list (hero, visible allied mobs and a
//     Life-Linked powered ally), the negative-buff sweep that keeps
//     AllyBuff/LostInventory, the Cleansing immunity prolong at talent 2+,
//     the Barrier shield and the hero's turn.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 49 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself (a scan for PowerBuff by name); LifeLinkSpell's buff is a name.
//   * `Dungeon.level.mobs.toArray(new Mob[0])` becomes a copied vector, so the
//     walk sees Java's snapshot.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Flare VFX, hero.sprite.operate() and Sample audio.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class Cleanse extends ClericSpell (:44).
class Cleanse : public ClericSpell {
public:
	// Java: public static Cleanse INSTANCE = new Cleanse(); (:46).
	static Cleanse& INSTANCE;

	Cleanse() = default;
	~Cleanse() override = default;

	// Java (:48-51).
	int32_t icon() override;

	// Java (:53-56).
	float chargeUse(Hero& hero) override;

	// Java (:58-63).
	spd::String desc() override;

	// Java (:65-68).
	bool canCast(Hero& hero) override;

	// Java (:70-113).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
