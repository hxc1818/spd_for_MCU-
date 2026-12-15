// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlatformRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/PlatformRoom.java (116 lines)
//
// WHAT THIS IS: a chasm room crossed by EMPTY_SP platforms. The interior is
// recursively split while the split chance grows with the platform area
// (0% at area 25, 100% at area 36), with a one-tile bridge added between the
// two halves of every split.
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

class PlatformRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"PlatformRoom";

	PlatformRoom();

	// Java: @Override public int minWidth()/minHeight() (:35-43)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:45-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void merge(Level l, Room other, Rect merge,
	//                                    int mergeTerrain) (:50-59)
	void merge(Level& l, Room& other,
	           const spd::game::com::watabou::utils::Rect& merge,
	           int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:61-80)
	void paint(Level& level) override;

	// -fno-rtti type test: true for PlatformRoom, StandardRoom and Room. The
	// ChasmRoom half of merge()'s instanceof is answered by the registry name
	// (false until ChasmRoom is ported).
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private void splitPlatforms(Rect curPlatform,
	//                                   ArrayList<Rect> allPlatforms) (:82-114)
	void splitPlatforms(
		const spd::game::com::watabou::utils::Rect& curPlatform,
		spd::ArrayList<spd::game::com::watabou::utils::Rect>& allPlatforms);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
