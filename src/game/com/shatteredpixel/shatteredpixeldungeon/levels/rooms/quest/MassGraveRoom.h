// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MassGraveRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/MassGraveRoom.java (228 lines)
//
// WHAT THIS IS: the Necromancer's mass grave, a fixed 11x10 SpecialRoom
// entered from the bottom through a barricade. It scatters 1-2 skeletons in the
// top rows, then drops CorpseDust, two 1-coin Gold heaps, two 30% Gold rolls, a
// 60% random item and a 30% random armor into SKELETON heaps. Nested visuals
// draw the grave decoration and the two raised statues.
//
// PORTED:
//   * the fixed 11x10 min/max size;
//   * paint()'s BARRICADE entrance, PotionOfLiquidFlame spawn, WALL/
//     CUSTOM_DECO_EMPTY/STATUE/WALL_DECO layout, visual placement and the
//     skeleton loop (Skeleton IS ported; Java's per-iteration
//     `i <= Random.Int(2)` condition is kept exactly);
//   * the item list construction with Java's exact Random.Float() order and
//     the do/while placement search;
//   * canConnect(int) (BOTTOM only), canConnect(Point) (|x - centre.x| <= 2)
//     and canConnect(Room)'s three-room entrance walk.
//   * the nested Bones, MassGraveDeco and StatueRaised classes.
//
// SHADOW NOTES: Room::canConnect(int/Point/Room) are non-virtual in the ported
// Room (Room.h), so those overrides are C++ SHADOWS (documented, like
// RotHeart::beckon). The base calls inside them use Room:: explicitly.
//
// GUARDED:
//   * Level::drop (the heaps) and Heap::setHauntedIfCursed are a loud stub in
//     this build: the first item placement refuses after the exact draws.
//   * The nested visuals' create() need Assets textures / the noosa tilemap
//     layer; the classes are ported and registered, their inherited create()
//     refuses while `texture` is null.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

class MassGraveRoom : public special::SpecialRoom {
public:
	MassGraveRoom() = default;
	~MassGraveRoom() override = default;

	// Java: @Override public int minWidth() (:49-52), maxWidth, minHeight,
	// maxHeight (11x10 fixed)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: public void paint(Level level) (:55-124)
	void paint(Level& level) override;

	// Java: @Override public boolean canConnect(int direction) (:126-129).
	// C++ SHADOW of the non-virtual Room::canConnect(int).
	bool canConnect(int direction) const;
	// Java: @Override public boolean canConnect(Point p) (:131-134).
	// C++ SHADOW of the non-virtual Room::canConnect(Point).
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;
	// Java: @Override public boolean canConnect(Room r) (:136-160).
	// C++ SHADOW of the non-virtual Room::canConnect(Room).
	bool canConnect(Room& r) const;

	const char* javaClassName() const override;

	// Java: public static class Bones extends CustomTilemap (:163-199).
	// Pre-v4.0 save layout.
	class Bones : public tiles::CustomTilemap {
	public:
		Bones();
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x,
		                                                     int y);
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		const char* javaClassName() const override;
	};

	// Java: public static class MassGraveDeco extends CustomTilemap
	// (:201-251)
	class MassGraveDeco : public tiles::CustomTilemap {
	public:
		MassGraveDeco();
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		const char* javaClassName() const override;
	};

	// Java: public static class StatueRaised extends CustomTilemap (:253-267)
	class StatueRaised : public tiles::CustomTilemap {
	public:
		StatueRaised();
		const char* javaClassName() const override;
	};
};

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
