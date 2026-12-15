// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// StandardBridgeRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/StandardBridgeRoom.java (185 lines)
//
// WHAT THIS IS: the abstract standard room that lays a "space" strip across the
// room and a one-tile bridge through it, choosing the strip's orientation from
// the doors (or the room shape). Concrete subclasses pick the space terrain and
// the maximum bridge width (WaterBridgeRoom in this wave).
//
// ABSTRACT, exactly like Java: maxBridgeWidth() and spaceTile() are pure
// virtuals. There is no SPD_REGISTER_CLASS entry for it (Java's registry cannot
// instantiate an abstract class either).
#pragma once

#include <optional>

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

class StandardBridgeRoom : public StandardRoom {
public:
	// Dotted Java name. It is abstract, so this is never a registry key, but
	// the port keeps a name for the -fno-rtti type tests.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"StandardBridgeRoom";

	// Java: @Override public int minWidth()/minHeight() (:39-46)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean canMerge(...) (:49-52)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:55-57)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:60-62)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: @Override public void paint(Level level) (:69-174)
	void paint(Level& level) override;

	// Registry identity (abstract class, never registered).
	const char* javaClassName() const override;

protected:
	// Java: protected Rect spaceRect; protected Rect bridgeRect; (:65-66)
	// Java leaves them null until paint() places them; std::nullopt is null.
	std::optional<spd::game::com::watabou::utils::Rect> spaceRect;
	std::optional<spd::game::com::watabou::utils::Rect> bridgeRect;

	// Java: protected abstract int maxBridgeWidth(int roomDimension) (:176)
	virtual int maxBridgeWidth(int roomDimension) = 0;

	// Java: protected abstract int spaceTile() (:178)
	virtual int spaceTile() = 0;

	// Java: protected int bridgeTile() -- defaults to special terrain (:181-183)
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
