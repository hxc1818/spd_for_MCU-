// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// TornPage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   TornPage.java (45 lines): the instance initialiser (image only -- an
//   unported asset id) and doEffect(Hero) (:37-43):
//
//     int toHeal = Math.round(hero.HT/10f);
//     hero.HP = Math.min(hero.HP + toHeal, hero.HT);
//     hero.sprite.showStatusWithIcon(POSITIVE, ...toHeal..., HEALING);
//     Sample.INSTANCE.play(Assets.Sounds.READ);
//
// PORTED: the heal itself -- Math.round(hero.HT/10f) (spd::Math::round is
// Java's floor(x + 0.5)) and the clamped HP assignment.
// LOUD STUB: the floating healing text needs CharSprite and FloatingText; it
// refuses only when a sprite exists (the headless build has none).
// SKIPPED (presentation only, documented): the read sound -- Assets.Sounds
// and its id are unported.
//
// ASSETS: image = ItemSpriteSheet.TORN_PAGE is not reproducible; image_ keeps
// Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

class TornPage : public RemainsItem {
public:
	TornPage();

	// Java (:37-43).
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
