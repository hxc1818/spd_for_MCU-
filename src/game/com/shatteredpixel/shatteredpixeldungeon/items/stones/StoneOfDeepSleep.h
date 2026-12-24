// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfDeepSleep (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfDeepSleep.java (59 lines)
//
// WHAT THIS IS: the runestone that puts the Mob on the thrown cell into a
// magical sleep.
//
// PORTED: activate() (:41-58) --
//   if (Actor.findChar(cell) != null) {
//       Char c = Actor.findChar(cell);
//       if (c instanceof Mob) Buff.affect(c, MagicalSleep.class);
//   }
// MagicalSleep is ported (actors/buffs/MagicalSleep.{h,cpp}); `c instanceof
// Mob` is the port's hierarchy seam (Char::asHero() == nullptr, documented in
// the .cpp).
//
// NOT PORTED: the instance initializer's image (:36-38), the sprite NOTE
// particles (:50) and Sample's lullaby (:56) -- unported asset id / pure VFX /
// audio.
//
// LINK ANCHOR: MagicalSleep is named only as a dotted string (Buff::affect
// takes the name), so StoneOfDeepSleep.cpp carries the never-called
// kLinkMagicalSleep thunk and reads it (the Acidic kLinkOoze rule).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfDeepSleep : public Runestone {
public:
	StoneOfDeepSleep();
	~StoneOfDeepSleep() override = default;

	// Java (:41-58).
	void activate(int32_t cell) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
