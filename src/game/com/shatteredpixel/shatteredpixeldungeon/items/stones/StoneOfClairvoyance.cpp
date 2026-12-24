// SPD-MCU -- port of ...items.stones.StoneOfClairvoyance. See
// StoneOfClairvoyance.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfClairvoyance.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfClairvoyance";

// Dungeon.level for Java's direct dereference (a null level is its NPE).
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java (:43-89).
StoneOfClairvoyance::StoneOfClairvoyance() {
	image_ = sprites::ItemSpriteSheet::STONE_CLAIRVOYANCE;
}

void StoneOfClairvoyance::activate(int32_t cell) {
	levels::Level& level = levelOrThrow("StoneOfClairvoyance::activate");

	// Java: Point c = Dungeon.level.cellToPoint(cell); (:44)
	const spd::game::com::watabou::utils::Point c = level.cellToPoint(cell);

	// Java: int[] rounding = ShadowCaster.rounding[DIST]; (:46)
	const std::vector<int32_t>& rounding =
		mechanics::ShadowCaster::rounding(DIST);

	int left;
	int right;
	int curr;
	// noticed only drives the unported SECRET sound below.
	bool noticed = false;

	// Java: for (int y = Math.max(0, c.y - DIST);
	//          y <= Math.min(Dungeon.level.height()-1, c.y + DIST); y++)
	// (:51)
	for (int y = spd::Math::max(0, c.y - DIST);
	     y <= spd::Math::min(level.height() - 1, c.y + DIST); y++) {
		const int dy = spd::Math::abs(c.y - y);
		// Java (:52-60).
		if (rounding[static_cast<size_t>(dy)] < dy) {
			left = c.x - rounding[static_cast<size_t>(dy)];
		} else {
			left = DIST;
			while (rounding[static_cast<size_t>(left)] <
			       rounding[static_cast<size_t>(dy)]) {
				left--;
			}
			left = c.x - left;
		}
		// Java (:61-62).
		right = spd::Math::min(level.width() - 1, c.x + c.x - left);
		left = spd::Math::max(0, left);

		// Java: for (curr = left + y * Dungeon.level.width();
		//          curr <= right + y * Dungeon.level.width(); curr++)
		// (:63)
		for (curr = left + y * level.width();
		     curr <= right + y * level.width(); curr++) {
			// Java: GameScene.checkedCell(curr, cell); (:65) -- tilemap
			// rendering only.

			// Java: Dungeon.level.mapped[curr] = true; (:66)
			level.mapped[static_cast<size_t>(curr)] = 1;

			// Java: if (Dungeon.level.secret[curr]) (:68)
			if (level.secret[static_cast<size_t>(curr)] != 0) {
				// Java: Dungeon.level.discover(curr); (:69)
				level.discover(curr);

				// Java: if (Dungeon.level.heroFOV[curr]) { (:71)
				if (level.heroFOV[static_cast<size_t>(curr)] != 0) {
					// Java: GameScene.discoverTile(curr, Dungeon.level.map[curr]);
					//       ScrollOfMagicMapping.discover(curr); (:72-73)
					// -- tilemap repaint plus Speck particles. Rendering
					// only, skipped exactly like ScrollOfMagicMapping's
					// doRead() skips its own discover().
					noticed = true;
				}
			}
		}
	}

	// Java: if (noticed) Sample.INSTANCE.play(Assets.Sounds.SECRET);
	//       Sample.INSTANCE.play(Assets.Sounds.TELEPORT);
	//       GameScene.updateFog(); (:81-86) -- audio and rendering.
	(void)noticed;
}

// -fno-rtti / Messages seams.

const char* StoneOfClairvoyance::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfClairvoyance::staticMessageClass() {
	static const messages::MessageClass kStoneOfClairvoyanceClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfClairvoyanceClass;
}

const messages::MessageClass* StoneOfClairvoyance::messageClass() const {
	return staticMessageClass();
}

bool StoneOfClairvoyance::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfClairvoyance = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfClairvoyance",
	StoneOfClairvoyance);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
