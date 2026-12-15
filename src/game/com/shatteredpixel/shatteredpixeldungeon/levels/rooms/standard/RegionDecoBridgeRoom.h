// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// RegionDecoBridgeRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/RegionDecoBridgeRoom.java (46 lines)
//
// WHAT THIS IS: StandardBridgeRoom with a one-tile-wide bridge, a
// REGION_DECO_ALT open space and an EMPTY_SP bridge. "Doesn't look much like a
// bridge, but can easily use it internally" (Java's comment).
//
// MISSING BASE CLASS DEVIATION: StandardBridgeRoom is not ported at this
// commit (it is in the generator's skip report). Rather than include a header
// that does not exist, this class extends StandardRoom directly and carries
// StandardBridgeRoom's ported body verbatim: min size 5, the spaceRect/
// bridgeRect bookkeeping, canMerge against spaceTile(), the item/character
// exclusion zones and paint()'s door-count/space-selection logic.
// isInstanceOf() still answers true for StandardBridgeRoom's Java name, so an
// `instanceof StandardBridgeRoom` check behaves like Java. When
// StandardBridgeRoom lands, integration should re-parent this class and delete
// the inlined body.
//
// REPRESENTATION NOTE: Java's nullable `protected Rect spaceRect/bridgeRect`
// become spd::Ref<Rect>, so `spaceRect == null` stays spelled as a nullptr
// test.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class RegionDecoBridgeRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"RegionDecoBridgeRoom";

	RegionDecoBridgeRoom();

	// Java: @Override public int minWidth()/minHeight()
	// (StandardBridgeRoom.java:38-46)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs()
	// (RegionDecoBridgeRoom.java:30-32) -- "can be large because the line
	// breaks the space up".
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain)
	// (StandardBridgeRoom.java:48-52)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l)
	// (:54-57) / canPlaceCharacter (:59-62)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: @Override public void paint(Level level)
	// (StandardBridgeRoom.java:68-174)
	void paint(Level& level) override;

	// -fno-rtti type test: this class, the unported StandardBridgeRoom base and
	// StandardRoom/Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected Rect spaceRect; protected Rect bridgeRect;
	// (StandardBridgeRoom.java:65-66) -- nullable, hence Ref.
	spd::Ref<spd::game::com::watabou::utils::Rect> spaceRect;
	spd::Ref<spd::game::com::watabou::utils::Rect> bridgeRect;

	// Java: protected abstract int maxBridgeWidth(int roomDimension)
	// (StandardBridgeRoom.java:176). RegionDecoBridgeRoom returns 1
	// (RegionDecoBridgeRoom.java:34-36).
	virtual int maxBridgeWidth(int roomDimension);
	// Java: protected abstract int spaceTile() (:178). Returns
	// Terrain.REGION_DECO_ALT here (:38-40).
	virtual int spaceTile();
	// Java: protected int bridgeTile() { return Terrain.EMPTY_SP; } (:180-183),
	// overridden to EMPTY_SP in RegionDecoBridgeRoom (:42-45).
	virtual int bridgeTile();
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
