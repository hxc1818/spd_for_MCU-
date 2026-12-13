// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BuffIndicator
// (SPN v4.0.3), surface: one constant.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BuffIndicator.java
// reduced to the single member the headless actor/buff batch reads:
//
//   public static final int NONE = 127;   (BuffIndicator.java:49)
//
// Buff.java's icon() (:94-96) returns it, and every buff subclass that draws
// an icon overrides icon() with a different constant from the same class.
//
// NOT PORTED (needs the noosa UI layer, which is a later batch):
//   * the BuffIndicator noosa Component itself, its layout, and the
//     per-instance icon cache;
//   * every other icon constant (POSITIVE/NEGATIVE/WARNING icons etc.) --
//     each is only read by a subclass that also needs Image/Icon, so they
//     land with those subclasses, not speculatively here;
//   * refreshHeroIcons() and the static instance plumbing.
//
// A class with a constexpr inside a header is the whole port; adding the UI
// later fills this same file out without touching any caller.
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class BuffIndicator {
public:
	// Java: public static final int NONE = 127; (:49). An icon id meaning
	// "this buff draws nothing".
	static constexpr int32_t NONE = 127;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
