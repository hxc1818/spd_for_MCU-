// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.RegularPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   RegularPainter.java (508 lines)
//
// WHAT THIS IS: the base painter for ordinary dungeon floors. It
//   * shifts the room list into the level and sizes the map (:84-121);
//   * shuffles the rooms and paints each one after placing its doors
//     (:122-131, :160-184);
//   * turns the shared doors into terrain, merging rooms where possible and
//     deciding hidden/locked/unlocked door types (:199-308, :310-364);
//   * pushes a *separate* seeded generator for the optional water, grass and
//     trap passes plus decorate(), so their extra draws cannot perturb the
//     rest of level generation (:135-153);
//   * paints water/grass patches from Patch (:366-427);
//   * paints traps (:429-506): collects valid (EMPTY) cells, clamps to one
//     trap per five cells, selects a Trap subclass by weighted chance from
//     the registry (Reflection.newInstance), picks a cell (open-space first
//     for traps that ask for it), reveals or hides it by
//     TrapMechanism's chance and installs it through Level::setTrap.
//
// RNG ORDER IS THE CONTRACT. Every pass is copied statement by statement:
// shuffle order, Random.element on door spots, the two-int Rect.center() draws
// in mergeRooms, Graph's BFS, the push/pop around the decoration passes, and
// the trap pass's chances/element draws.
//
// SEAM
//   * paintTraps() aborts loudly when the level's trapClasses()/trapChances()
//     are empty: CityLevel, PrisonLevel, CavesLevel and HallsLevel still
//     return {} because their Trap subclass tables were never wired in
//     (their own files, outside this lane). Java always has a table there.
//
// SEAMS (function pointers, like Level's CharLargeCheck):
//   * SPDSettings.intro() (:271) and Document.ADVENTURERS_GUIDE.isPageFound(
//     Document.GUIDE_SEARCHING) (:272) are UI/player state. Defaults disable
//     the tutorial-only door hiding (intro false, page found); the UI port
//     installs the real settings.
//
// NOT PORTED: nothing else in the Java file is skipped. The StandardRoom cast
// (:213-214) is guarded by the -fno-rtti isInstanceOf() chain (Room.h) and
// throws ClassCastException exactly where Java would.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class Level;

namespace rooms {
class Room;
}  // namespace rooms

namespace painters {

using rooms::Room;

class RegularPainter : public Painter {
public:
	RegularPainter() = default;
	~RegularPainter() override = default;

	// Java: public RegularPainter setWater(float fill, int smoothness)
	// (:53-57)
	RegularPainter& setWater(float fill, int smoothness);

	// Java: public RegularPainter setGrass(float fill, int smoothness)
	// (:62-66)
	RegularPainter& setGrass(float fill, int smoothness);

	// Java: public RegularPainter setTraps(int num, Class<?>[] classes,
	//                                      float[] chances) (:72-77)
	// The class entries are the save registry's Class* (Java Class<?>).
	RegularPainter& setTraps(int num,
	                         const std::vector<const spd::Class*>& classes,
	                         const std::vector<float>& chances);

	// Java: public boolean paint(Level level, ArrayList<Room> rooms)
	// (:84-156)
	bool paint(Level& level, spd::ArrayList<Room*>& rooms) override;

	// Java's paint(level, null) path (:86, :114-120). A separate overload
	// because a C++ reference cannot be null; the body is the same.
	bool paint(Level& level);

	// ------------------------------------------------------------------
	// SEAMS for the tutorial-only door hiding (:268-275).
	// Defaults: intro() false, guide page found -- no tutorial behaviour.
	// ------------------------------------------------------------------
	typedef bool (*BoolProvider)();
	static void setIntroProvider(BoolProvider provider);
	static void setGuideSearchingFoundProvider(BoolProvider provider);

	// Java: public float hiddenDoorChance(Level l) (:186-197)
	float hiddenDoorChance(Level& l);

protected:
	// Java: protected int padding(Level level) (:79-81)
	virtual int padding(Level& level);

	// Java: protected abstract void decorate(Level level,
	//                                        ArrayList<Room> rooms) (:158)
	virtual void decorate(Level& level, spd::ArrayList<Room*>& rooms) = 0;

	// Java: protected void paintDoors(Level l, ArrayList<Room> rooms)
	// (:199-308)
	virtual void paintDoors(Level& l, spd::ArrayList<Room*>& rooms);

	// Java: protected boolean mergeRooms(Level l, Room r, Room n, Point start,
	//                                     int mergeTerrain) (:310-364).
	// `start` is Java's nullable Point (null when called from the decorate
	// passes).
	bool mergeRooms(Level& l, Room& r, Room& n,
	                const spd::game::com::watabou::utils::Point* start,
	                int mergeTerrain);

	// Java: protected void paintWater/…Grass/…Traps (:366-506)
	void paintWater(Level& l, spd::ArrayList<Room*>& rooms);
	void paintGrass(Level& l, spd::ArrayList<Room*>& rooms);
	void paintTraps(Level& l, spd::ArrayList<Room*>& rooms);

private:
	// Shared body of the two paint() entry points; `roomsOrNull` is Java's
	// nullable argument.
	bool paintImpl(Level& level, spd::ArrayList<Room*>* roomsOrNull);

	// Java: private void placeDoors(Room r) (:160-184)
	void placeDoors(Room& r);

	float waterFill = 0.0f;
	int waterSmoothness = 0;

	float grassFill = 0.0f;
	int grassSmoothness = 0;

	int nTraps = 0;
	std::vector<const spd::Class*> trapClasses;
	std::vector<float> trapChances;
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
