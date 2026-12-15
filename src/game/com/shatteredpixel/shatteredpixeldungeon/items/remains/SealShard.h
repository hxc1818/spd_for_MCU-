// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// SealShard (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   SealShard.java (46 lines): the instance initialiser (image only -- an
//   unported asset id) and doEffect(Hero) (:39-44):
//
//     Buff.affect(hero, Barrier.class).incShield(Math.round(hero.HT/5f));
//     hero.sprite.showStatusWithIcon(POSITIVE, ...HT/5f..., SHIELDING);
//     Sample.INSTANCE.play(Assets.Sounds.UNLOCK);
//
// PORTED: the Barrier shield amount -- Math.round(hero.HT/5f) through the real
// Barrier buff (spd::Math::round is Java's floor(x + 0.5)).
// LOUD STUB: the floating status text needs CharSprite and FloatingText; it
// refuses only when a sprite exists (the headless build has none).
// SKIPPED (presentation only, documented): the unlock sound -- Assets.Sounds
// and its id are unported.
//
// ASSETS: image = ItemSpriteSheet.SEAL_SHARD is not reproducible; image_ keeps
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

class SealShard : public RemainsItem {
public:
	SealShard();

	// Java (:39-44).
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
