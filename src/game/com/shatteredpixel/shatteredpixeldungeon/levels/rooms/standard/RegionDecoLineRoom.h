// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RegionDecoLineRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/RegionDecoLineRoom.java (33 lines)
//
// WHAT THIS IS: StatueLineRoom with the decoration terrain changed from STATUE
// to REGION_DECO.
//
// MISSING BASE CLASS DEVIATION: StatueLineRoom is not ported at this commit
// (it is in the generator's skip report). Rather than include a header that
// does not exist, this class extends StandardRoom directly and carries
// StatueLineRoom's ported body (min size, the four side-preference weights,
// Random.chances selection and fillAlongSide) verbatim. isInstanceOf() still
// answers true for StatueLineRoom's Java name, so an `instanceof
// StatueLineRoom` check behaves like Java. When StatueLineRoom lands,
// integration should re-parent this class and delete the inlined body.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class RegionDecoLineRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"RegionDecoLineRoom";

	// Java: @Override public int minWidth()/minHeight() (:33-40 of
	// StatueLineRoom.java)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (StatueLineRoom.java:48-86)
	void paint(Level& level) override;

	// -fno-rtti type test: this class, the unported StatueLineRoom base and
	// StandardRoom/Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int decoTerrain() { return Terrain.REGION_DECO; }
	// (RegionDecoLineRoom.java:28-31)
	virtual int decoTerrain();

private:
	// Java: private void fillAlongSide(Integer side, Level level)
	// (StatueLineRoom.java:92-107)
	void fillAlongSide(int side, Level& level);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
