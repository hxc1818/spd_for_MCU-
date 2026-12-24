// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfBlast (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfBlast.java (38 lines)
//
// WHAT THIS IS: the runestone that detonates a conjured bomb on the thrown
// cell.
//
// PORTED IN FULL: activate() (:34-36) --
//   new Bomb.ConjuredBomb().explode(cell);
// Bomb and its nested ConjuredBomb are ported (items/bombs/Bomb.{h,cpp}), and
// Bomb::explode() is the real destructive blast, so this stone runs the whole
// Java effect. Its unported visual/audio tail is documented in Bomb.h.
//
// NOT PORTED: the instance initializer's image = ItemSpriteSheet.STONE_BLAST
// (:29-31) -- an unported asset id, so image_ keeps Item's default (the
// Dagger policy).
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

class StoneOfBlast : public Runestone {
public:
	StoneOfBlast();
	~StoneOfBlast() override = default;

	// Java (:34-36).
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
