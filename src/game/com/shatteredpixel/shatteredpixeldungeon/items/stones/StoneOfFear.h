// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfFear (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfFear.java (55 lines)
//
// WHAT THIS IS: the runestone that fills the char on the thrown cell with
// Terror, unless that char is an ally.
//
// PORTED: activate() (:42-53) --
//   Char ch = Actor.findChar(cell);
//   if (ch != null && ch.alignment != Char.Alignment.ALLY)
//       Buff.affect(ch, Terror.class, Terror.DURATION).object = curUser.id();
// Terror is ported (actors/buffs/Terror.{h,cpp}), Actor.findChar,
// Char::alignment and Actor::id are ported, so the whole effect is real. A
// null curUser is Java's NPE at curUser.id() and refuses loudly.
//
// NOT PORTED: the instance initializer's image (:37-39), the Flare burst
// (:50) and Sample audio (:51) -- unported asset id / pure VFX / audio.
//
// LINK ANCHOR: Terror is named only as a dotted string (Buff::affect takes
// the name) and through its compile-time DURATION, so StoneOfFear.cpp carries
// the never-called kLinkTerror thunk and reads it, keeping Terror.cpp.obj and
// its SPD_REGISTER_CLASS initializer in a static-archive link (the Acidic
// kLinkOoze rule).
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

class StoneOfFear : public Runestone {
public:
	StoneOfFear();
	~StoneOfFear() override = default;

	// Java (:42-53).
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
