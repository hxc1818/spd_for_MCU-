// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// FlashBangBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   FlashBangBomb.java (99 lines)
//
// PORTED:
//   * explosionRange() = 2 (:54);
//   * explode() (:59-92): after the shared blast, every Char within range
//     takes Math.round(NormalIntRange(...) / 4f) as an Electricity-sourced hit,
//     a surviving target is paralysed for Paralysis.DURATION, the hero's
//     screen flash is requested through the ported GameScene::flash, and a
//     hero death is a loud refusal (Badges/GLog/Dungeon.fail unported);
//   * value() = quantity * (20 + 30) (:95-99).
// OMITTED: image = ItemSpriteSheet.FLASHBANG (asset id), the SparkParticle
//   burst, the Lightning arc overlay and the LIGHTNING sound -- pure VFX/audio.
//
// DISPATCH: Bomb::explode is virtual, so the Fuse's Bomb* reaches this
// override.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

class FlashBangBomb : public Bomb {
public:
	FlashBangBomb();
	~FlashBangBomb() override = default;

	// Java: @Override protected int explosionRange() (:54). Public here for
	// the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:59-92).
	void explode(int32_t cell) override;

	// Java: @Override public int value() (:95-99).
	int value() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
