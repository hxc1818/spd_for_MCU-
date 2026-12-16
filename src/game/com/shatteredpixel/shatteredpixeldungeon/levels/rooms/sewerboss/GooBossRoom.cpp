// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.GooBossRoom
// (SPN v4.0.3). See GooBossRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/GooBossRoom.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/DiamondGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThickPillarsGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThinPillarsGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/WalledGooRoom.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

using spd::game::com::watabou::utils::Random;

using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Tilemap;

namespace {

// Java indexes int[] unchecked and throws ArrayIndexOutOfBoundsException;
// std::vector would be undefined behaviour.
void javaSet(std::vector<int>& a, int i, int value, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

}  // namespace

// Java: the implicit constructor runs StandardRoom's `{ setSizeCat(); }`
// initialiser, which dispatches VIRTUALLY to this class's sizeCatProbs().
// A C++ base constructor cannot, so StandardRoom(DeferSizeCat) draws nothing
// and the one draw happens here, with the {0,1,0} table -- same RNG count as
// Java (see StandardRoom.h).
GooBossRoom::GooBossRoom() : StandardRoom(DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() (:39-42)
std::array<float, 3> GooBossRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:44-47)
bool GooBossRoom::canMerge(Level& l, Room& other,
                           const spd::game::com::watabou::utils::Point& p,
                           int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return false;
}

// Java: public static GooBossRoom randomGooRoom() (:49-60)
spd::Ref<GooBossRoom> GooBossRoom::randomGooRoom() {
	switch (Random::Int(4)) {
	case 1:
		return spd::makeRef<WalledGooRoom>();
	case 2:
		return spd::makeRef<ThinPillarsGooRoom>();
	case 3:
		return spd::makeRef<ThickPillarsGooRoom>();
	case 0:
	default:
		// Java shares this body with `default`.
		return spd::makeRef<DiamondGooRoom>();
	}
}

// Java: protected void setupGooNest(Level level) (:59-64)
void GooBossRoom::setupGooNest(Level& level) {
	// Java: GooNest nest = new GooNest();
	//       nest.setRect(left + width()/2 - 2, top + height()/2 - 2,
	//                     4 + width()%2, 4 + height()%2);
	//       level.customTiles.add(nest);
	const spd::Ref<GooNest> nest = spd::makeRef<GooNest>();
	nest->setRect(left + width() / 2 - 2, top + height() / 2 - 2,
	              4 + width() % 2, 4 + height() % 2);
	level.customTiles.add(nest);
}

// ---------------------------------------------------------------------------
// GooNest (:66-124)
// ---------------------------------------------------------------------------

// Java's instance initializer (:68-70): texture = Assets.Environment.SEWER_BOSS.
GooBossRoom::GooNest::GooNest() {
	// TODO(Assets): Assets.Environment.SEWER_BOSS is only a path constant in
	// the port -- there is no texture pipeline, so `texture` keeps its null
	// default and CustomTilemap::create() refuses loudly if it is reached.
	// tileW/tileH are not touched here: Java's initializer leaves them at the
	// CustomTilemap default 1.
}

// Java: @Override public Tilemap create() (:72-118)
spd::Ref<Tilemap> GooBossRoom::GooNest::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<Tilemap> v = CustomTilemap::create();

	// Java: int[] data = new int[tileW*tileH];
	if (tileW < 0 || tileH < 0) {
		spd::throwJavaException("NegativeArraySizeException",
		                        "GooNest::create: %d x %d", tileW, tileH);
	}
	std::vector<int> data(static_cast<size_t>(tileW) *
	                         static_cast<size_t>(tileH),
	                     0);

	for (int x = 0; x < tileW; x++) {
		for (int y = 0; y < tileH; y++) {
			int value;
			// corners
			if ((x == 0 || x == tileW - 1) && (y == 0 || y == tileH - 1)) {
				value = -1;
			// adjacent to corners
			} else if ((x == 1 && y == 0) || (x == 0 && y == 1)) {
				value = 0;
			} else if ((x == tileW - 2 && y == 0) ||
			           (x == tileW - 1 && y == 1)) {
				value = 1;
			} else if ((x == 1 && y == tileH - 1) ||
			           (x == 0 && y == tileH - 2)) {
				value = 2;
			} else if ((x == tileW - 2 && y == tileH - 1) ||
			           (x == tileW - 1 && y == tileH - 2)) {
				value = 3;
			// sides
			} else if (x == 0) {
				value = 4;
			} else if (y == 0) {
				value = 5;
			} else if (x == tileW - 1) {
				value = 6;
			} else if (y == tileH - 1) {
				value = 7;
			// inside
			} else {
				value = 8;
			}
			javaSet(data, x + tileW * y, value, "GooNest::create");
		}
	}

	// Java: v.map( data, tileW ); return v;
	// v is null only when super.create() refused (texture unported); the Java
	// NPE is replaced by the documented refusal above.
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:120-123)
spd::Ref<Image> GooBossRoom::GooNest::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

const char* GooBossRoom::GooNest::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "GooBossRoom$GooNest";
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations. GooBossRoom itself is abstract in Java and stays unregistered.
namespace {

const bool kRegisteredGooNest = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"GooBossRoom$GooNest",
	GooBossRoom::GooNest);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
