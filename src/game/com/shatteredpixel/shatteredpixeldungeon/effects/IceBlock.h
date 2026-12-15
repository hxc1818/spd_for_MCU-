// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.IceBlock
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   IceBlock.java
//
// WHAT THIS IS: the icy blue tint applied to a frozen character sprite, with a
// fade-in phase; melt() clears it and (if visible) splashes.
//
// UNPORTED DEPENDENCIES: sprites.CharSprite, Splash's sprite anchor and the
// Sample audio are not usable here. The class keeps Java's null checks and
// refuses loudly when a sprite exists; with the headless null sprite it only
// runs the phase clock.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Gizmo.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace sprites { class CharSprite; }

namespace effects {

class IceBlock : public watabou::noosa::Gizmo {
public:
	// Java: public IceBlock( CharSprite target ) (:32-38)
	explicit IceBlock(sprites::CharSprite* targetSprite);

	// Java: @Override public void update() (:40-48)
	void update() override;

	// Java: public void melt() (:50-58)
	void melt();

	// Java: public static IceBlock freeze( CharSprite sprite ) (:60-67)
	static spd::Ref<IceBlock> freeze(sprites::CharSprite* sprite);

private:
	// Java: private float phase; (:27)
	float phase = 0;

	// Java: private CharSprite target; (:29)
	sprites::CharSprite* target = nullptr;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
