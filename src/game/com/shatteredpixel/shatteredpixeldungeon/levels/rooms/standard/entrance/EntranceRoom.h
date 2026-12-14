// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// EntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/EntranceRoom.java (188 lines)
//
// WHAT THIS IS: the level's entrance room. paint() walls the perimeter,
// empties the interior, sets every connected door to REGULAR, drops the
// ENTRANCE tile at a random inner cell (retrying while a mob stands there) and
// records SURFACE on floor 1 / REGULAR_ENTRANCE otherwise. It raises the
// minimum size to 5x5, refuses to merge on floors 1-2 and refuses traps on
// floor 1.
//
// NOT PORTED: placeEarlyGuidePages() needs Document, Guidebook, GuidePage,
// SPDSettings.intro() and Level::drop(). None exists in C++ yet, so the method
// is a documented no-op (see the .cpp TODO). createEntrance()'s 20 concrete
// variants are also unported; rather than aborting a whole level, the factory
// returns the base EntranceRoom, which is the selected room minus its variant
// decoration.
//
// CONSTRUCTOR: Java's implicit constructor runs StandardRoom's instance
// initialiser, which draws sizeCat once from the default {1,0,0} table (there
// is no sizeCatProbs() override here), so the defaulted C++ constructor
// matches. canConnect() is not overridden in Java either; it stays Room's.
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
namespace entrance {

class EntranceRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"EntranceRoom";

	EntranceRoom() = default;
	~EntranceRoom() override = default;

	// Java: @Override public int minWidth()/minHeight() (:44-52). maxWidth()
	// and maxHeight() are NOT overridden in Java and stay StandardRoom's.
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isEntrance() (:54-57)
	bool isEntrance() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                        int mergeTerrain) (:59-66)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceTrap(Point p) (:68-75)
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;

	// Java: public void paint(Level level) (:77-100)
	void paint(Level& level) override;

	// Java: public static void placeEarlyGuidePages(Level level, Room r)
	// (:102-133). No-op until Document/Guidebook/GuidePage are ported.
	static void placeEarlyGuidePages(Level& level, Room& r);

	// Java: public static StandardRoom createEntrance() (:184-186). Selects
	// from Java's 20-entry table with the depth chance rows; no variant is
	// ported, so the selection falls back to EntranceRoom.
	static StandardRoom* createEntrance();

	// -fno-rtti type test (Room.h): true for EntranceRoom, StandardRoom, Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
