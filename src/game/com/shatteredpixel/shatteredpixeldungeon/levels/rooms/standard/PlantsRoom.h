// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlantsRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/PlantsRoom.java (128 lines)
//
// WHAT THIS IS: a grassy room that plants one, two or four random seeds in a
// cross pattern, and refuses to merge with non-plant rooms as grass.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once (StandardRoom.h).
//
// UNPORTED DEPENDENCIES (documented, not silent):
//   * Level::plant() is not declared in the C++ Level yet. The .cpp reproduces
//     its representable body (wither, terrain conversion, Seed::couch,
//     plants.put) and omits GameScene and the Actor/Lotus trigger loop.
//   * GameScene and WandOfRegrowth.Lotus are unported; the omitted lines are
//     named in the .cpp.
//   * `other instanceof GrassyGraveRoom` is asked through isInstanceOf and is
//     false until GrassyGraveRoom is ported (Room.h documents the hazard).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class PlantsRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"PlantsRoom";

	PlantsRoom();

	// Java: @Override public int minWidth()/minHeight() (:39-46)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:49-51)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void merge(Level l, Room other, Rect merge,
	//                                   int mergeTerrain) (:54-61)
	void merge(Level& l, Room& other,
	           const spd::game::com::watabou::utils::Rect& mergeRect,
	           int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:64-119)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:122-124)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:127-129)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// -fno-rtti type test: this class's own name (added for the merge check
	// Java spells `other instanceof PlantsRoom`).
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
