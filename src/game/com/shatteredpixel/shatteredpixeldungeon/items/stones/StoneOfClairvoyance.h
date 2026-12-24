// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfClairvoyance (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfClairvoyance.java (91 lines)
//
// WHAT THIS IS: the runestone that maps a 20-cell-radius disc around the
// thrown cell and discovers every secret tile inside it.
//
// PORTED: activate() (:43-89) --
//   Point c = Dungeon.level.cellToPoint(cell);
//   int[] rounding = ShadowCaster.rounding[DIST];
//   the per-row left/right span walk, Dungeon.level.mapped[curr] = true,
//   Dungeon.level.discover(curr) for a secret tile, and the noticed flag that
//   drives the SECRET sound.
// Level's arrays and Point, ShadowCaster::rounding and Level::discover are
// ported, so the map-revealing state changes are real. Java's static final
// DIST = 20 (:36) is kept.
//
// NOT PORTED (documented at the call site in the .cpp):
//   * GameScene.checkedCell(curr, cell) (:65), GameScene.discoverTile()
//     (:72), GameScene.updateFog() (:86) -- tilemap rendering;
//   * ScrollOfMagicMapping.discover(curr) (:73) -- the port's own loud VFX
//     stub (Speck particles), skipped here exactly like ScrollOfMagicMapping's
//     doRead() skips its own discover();
//   * Sample SECRET/TELEPORT (:82, :85) -- audio;
//   * the instance initializer's image (:38-40) -- an unported asset id.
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

class StoneOfClairvoyance : public Runestone {
public:
	// Java (:36): private static final int DIST = 20;
	static constexpr int32_t DIST = 20;

	StoneOfClairvoyance();
	~StoneOfClairvoyance() override = default;

	// Java (:43-89).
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
