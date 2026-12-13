// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StandardRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/StandardRoom.java (194 lines)
//
// WHAT THIS IS: the standard-room generator base. It picks a SizeCategory
// (NORMAL/LARGE/GIANT, each with a min/max dimension and a room value) and
// derives min/max width/height, spawn weight and connection weight from it.
// ExitRoom is the one concrete room in this pilot; every other concrete
// standard room is still an unported registry stub, so createRoom() refuses
// loudly instead of guessing.
//
// REPRESENTATION DECISION -- enum with data
//   Java's SizeCategory constants carry `minDim`, `maxDim` and `roomValue`.
//   A C++ scoped enum cannot, so each constant is a static instance of the
//   nested SizeCategory class (same pattern as Dungeon::LimitedDrops), and the
//   `sizeCat` field is a POINTER to one of them: `sizeCat->minDim` is Java's
//   `sizeCat.minDim`, and a pointer can be reassigned like Java's enum
//   reference. `SizeCategory::values()` is the declaration-order array.
//
// CONSTRUCTOR ORDER CAVEAT
//   Java's instance initialiser `{ setSizeCat(); }` runs after the super
//   constructor and dispatches virtually, so a subclass override of
//   sizeCatProbs() participates. In C++ the call happens in the StandardRoom
//   constructor body, where virtual dispatch resolves to StandardRoom. No
//   ported room overrides sizeCatProbs(); a future one that does must re-run
//   setSizeCat() from its own constructor and document the extra draws.
#pragma once

#include <array>
#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class StandardRoom : public Room {
public:
	// Java: public enum SizeCategory { NORMAL(4,10,1), LARGE(10,14,2),
	//                                  GIANT(14,18,3); } (:36-51)
	class SizeCategory {
	public:
		const char* name;
		int minDim;
		int maxDim;
		int roomValue;

		SizeCategory(const char* name, int minDim, int maxDim, int roomValue);

		// Declaration order, exactly Java's values().
		static const SizeCategory NORMAL;
		static const SizeCategory LARGE;
		static const SizeCategory GIANT;

		// Java's SizeCategory.values().
		static const std::array<const SizeCategory*, 3>& values();
	};

	// Java: public SizeCategory sizeCat; { setSizeCat(); } (:53-54)
	const SizeCategory* sizeCat = nullptr;

	StandardRoom();

	// Java: public float[] sizeCatProbs() (:58-61) -- always normal by default.
	virtual std::array<float, 3> sizeCatProbs() const;

	// Java: public boolean setSizeCat() (:63-65)
	bool setSizeCat();
	// Java: public boolean setSizeCat(int maxRoomValue) (:68-70)
	bool setSizeCat(int maxRoomValue);
	// Java: public boolean setSizeCat(int minOrdinal, int maxOrdinal)
	// (:73-90)
	bool setSizeCat(int minOrdinal, int maxOrdinal);

	// Java: @Override public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:92-98)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: public int sizeFactor() (:102-104)
	int sizeFactor() const;

	// Java: public int mobSpawnWeight() (:106-111)
	int mobSpawnWeight() const;

	// Java: public int connectionWeight() (:113-115)
	int connectionWeight() const;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:117-121)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: public static StandardRoom createRoom() (:190-192). LOUD STUB:
	// the concrete standard room table is unported (every class it lists is
	// still a registry stub), so there is no honest room to return.
	static StandardRoom* createRoom();
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
