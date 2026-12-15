// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// BrokenStaff (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   BrokenStaff.java (43 lines): the instance initialiser (image only -- an
//   unported asset id) and doEffect(Hero) (:36-41):
//
//     hero.belongings.charge(1f);
//     ScrollOfRecharging.charge(hero);
//     Sample.INSTANCE.play(Assets.Sounds.CHARGEUP);
//
// LOUD STUB: Belongings.charge(float) is not in the ported Belongings. It is a
// real state change (it recharges wands/artifacts/rings in the inventory), so
// skipping it would silently change gameplay -- doEffect aborts naming it.
// The two following statements (the real ScrollOfRecharging particle helper
// and the audio) therefore never run; ScrollOfRecharging::charge is ported and
// would be Java's own no-op sprite burst.
//
// ASSETS: image = ItemSpriteSheet.BROKEN_STAFF is not reproducible; image_
// keeps Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

class BrokenStaff : public RemainsItem {
public:
	BrokenStaff();

	// Java (:36-41).
	void doEffect(actors::hero::Hero* hero) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
