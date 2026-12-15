// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Transmuting
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Transmuting.java
//
// WHAT THIS IS: the two-icon transmutation animation: the old icon fades in,
// then both cross-fade, then the new icon fades out and scales up.
//
// UNPORTED DEPENDENCIES
//   * ItemSprite and TalentIcon are not ported, so Java's
//     Transmuting(Item, Item) / Transmuting(Talent, Talent) constructors cannot
//     be built yet. The port keeps one constructor that takes the two ready
//     Images (the same fields the Java constructors assign), so the whole
//     animation state machine is real and testable.
//   * CharSprite is not ported: update()'s positioning against target.sprite
//     refuses loudly if a sprite ever exists; headless there is no target.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors { class Char; }

namespace effects {

class Transmuting : public watabou::noosa::ui::Component {
public:
	// The two Java constructors' shared body: oldSprite/newSprite are already
	// constructed (ItemSprite/TalentIcon in Java) and get added to the group.
	Transmuting(const spd::Ref<watabou::noosa::Image>& oldSprite,
	            const spd::Ref<watabou::noosa::Image>& newSprite);

	// Java: @Override public void update() (:106-152)
	void update() override;

private:
	// Java: private enum Phase { FADE_IN, TRANSMUTING, FADE_OUT } (:33-35)
	enum class Phase { FADE_IN, TRANSMUTING, FADE_OUT };

	// Java: private static final float FADE_IN_TIME = 0.2f;
	//   TRANSMUTING_TIME = 1.4f; FADE_OUT_TIME = 0.4f; (:37-39)
	static constexpr float FADE_IN_TIME = 0.2f;
	static constexpr float TRANSMUTING_TIME = 1.4f;
	static constexpr float FADE_OUT_TIME = 0.4f;
	// Java: private static final float ALPHA = 0.6f; (:41)
	static constexpr float ALPHA = 0.6f;

	// Java: Image oldSprite; Image newSprite; (:43-44)
	spd::Ref<watabou::noosa::Image> oldSprite;
	spd::Ref<watabou::noosa::Image> newSprite;

	// Java: private Char target; (:46)
	actors::Char* target = nullptr;

	// Java: private Phase phase; private float duration; private float passed;
	// (:48-50)
	Phase phase = Phase::FADE_IN;
	float duration = 0;
	float passed = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
