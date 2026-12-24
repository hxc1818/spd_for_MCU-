// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfBlink (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfBlink.java (57 lines)
//
// WHAT THIS IS: the runestone that teleports its thrower to the thrown cell.
//
// PORTED: throwPos() (:39-42), onThrow() (:45-51) and activate() (:54-56) --
//   throwPos: throwPath = new Ballistica(user.pos, dst, PROJECTILE);
//             return throwPath.collisionPos;
//   onThrow:  if (Actor.findChar(cell) != null && throwPath.dist >= 1)
//                 cell = throwPath.path.get(throwPath.dist-1);
//             throwPath = null; super.onThrow(cell);
//   activate: ScrollOfTeleportation.teleportToLocation(curUser, cell);
// Ballistica, Actor.findChar and ScrollOfTeleportation::teleportToLocation
// are all ported, so the whole Java effect is real. Java's null dereferences
// (throwPath after a bare onThrow, curUser before the teleport) refuse loudly
// instead of being UB.
//
// REPRESENTATION: Java's `private static Ballistica throwPath` becomes a
// file-local std::optional<Ballistica> in the .cpp (no other class reads it);
// Java's null is an empty optional.
//
// NOT PORTED: the instance initializer's image (:32-34) -- an unported asset
// id.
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

class StoneOfBlink : public Runestone {
public:
	StoneOfBlink();
	~StoneOfBlink() override = default;

	// Java (:39-42).
	int32_t throwPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:45-51).
	void onThrow(int32_t cell) override;

	// Java (:54-56).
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
