// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.BlacksmithRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/BlacksmithRoom.java (248 lines)
//
// WHAT THIS IS: the Blacksmith's smithy. A StandardRoom at least 8x8 with a
// walled shop floor, the Blacksmith NPC, a furnace overhang, two pedestal
// equipment drops, a BRANCH_EXIT transition on the top row, and the nested
// QuestEntrance/SmithyVisuals/FurnaceOverhang visuals.
//
// PORTED:
//   * minWidth()/minHeight() max(super, 8);
//   * paint()'s fills, door normalisation + drawInside, NPC placement and the
//     four furnace tiles around it, the pedestal equipment loop (Generator's
//     exact Random.oneOf draw), the entrance-side selection and transition,
//     and the three visual construction/placement calls -- in Java's order;
//   * canConnect(Room) / canConnect(Point) / maxConnections(TOP),
//     canPlaceCharacter/Item/Grass/Trap/Water and canMerge;
//   * the nested QuestEntrance, SmithyVisuals and FurnaceOverhang classes.
//
// SHADOW NOTES: Room::canConnect(Room) and Room::canConnect(Point) are
// non-virtual in the ported Room (Room.h), so those two overrides are C++
// SHADOWS (documented, like RotHeart::beckon). maxConnections IS virtual.
//
// GUARDED:
//   * `new Blacksmith()` -- Blacksmith is not ported (Wave 32A); resolved
//     through the runtime class registry, a missing entry refuses by name.
//   * Level::drop for the two equipment pedestals is a loud stub in this
//     build (Item/Heap placement in Level.cpp).
//   * The nested visuals' create() need Assets textures / the noosa tilemap
//     layer; the classes are ported and registered, their inherited create()
//     refuses while `texture` is null.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

class BlacksmithRoom : public standard::StandardRoom {
public:
	BlacksmithRoom();
	~BlacksmithRoom() override = default;

	// Java: @Override public int minWidth() (:44-47) / minHeight() (:49-52)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:54-124)
	void paint(Level& level) override;

	// Java: @Override public boolean canConnect(Room r) (:126-133).
	// C++ SHADOW of the non-virtual Room::canConnect(Room).
	bool canConnect(Room& r) const;
	// Java: @Override public int maxConnections(int direction) (:135-142)
	int maxConnections(int direction) const override;
	// Java: @Override public boolean canConnect(Point p) (:144-153).
	// C++ SHADOW of the non-virtual Room::canConnect(Point).
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:155-158)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;
	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:160-163)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	// Java: @Override public boolean canPlaceGrass(Point p) (:165-168)
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;
	// Java: @Override public boolean canPlaceTrap(Point p) (:170-173)
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;
	// Java: @Override public boolean canPlaceWater(Point p) (:175-178)
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                         int mergeTerrain) (:180-183)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	const char* javaClassName() const override;

	// Java: public static class QuestEntrance extends CustomTilemap
	// (:185-210)
	class QuestEntrance : public tiles::CustomTilemap {
	public:
		QuestEntrance();
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		const char* javaClassName() const override;
	};

	// Java: public static class SmithyVisuals extends CustomTilemap (:212-271)
	class SmithyVisuals : public tiles::CustomTilemap {
	public:
		SmithyVisuals();
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		const char* javaClassName() const override;
	};

	// Java: public static class FurnaceOverhang extends CustomTilemap
	// (:273-289)
	class FurnaceOverhang : public tiles::CustomTilemap {
	public:
		FurnaceOverhang();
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
