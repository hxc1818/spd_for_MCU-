// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.ImpShopkeeper
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/ImpShopkeeper.java (51 lines): the imp's shop variant.
//
// PORTED:
//   * the instance initializer (:31-33): spriteClass = ImpSprite;
//   * act() (:37-50) up to the greeting: the once-only heroFOV gate and the
//     seenBefore flag. The greeting text needs Hero::name() (not ported) and
//     GLog (not ported), so it refuses where Java would call yell(); with no
//     hero the gate has no subject and is skipped (the port's headless
//     policy), exactly like NPC::act's Bestiary line.
//   * the Shopkeeper inheritance for everything else.
//
// GUARDED: yell(...) (:42, :44) -- GLog and the hero name; loud refusal.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class ImpShopkeeper : public Shopkeeper {
public:
	ImpShopkeeper();
	~ImpShopkeeper() override = default;

	// Java: @Override protected boolean act() (:37-50).
	bool act() override;

	const char* javaClassName() const override;

private:
	// Java: private boolean seenBefore = false; (:35)
	bool seenBefore = false;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
