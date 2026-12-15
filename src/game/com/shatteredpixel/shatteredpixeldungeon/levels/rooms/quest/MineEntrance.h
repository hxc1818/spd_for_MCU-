// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineEntrance
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/MineEntrance.java (167 lines)
//
// WHAT THIS IS: the entrance room of the Blacksmith's mining branch. It is a
// CaveRoom with a forced NORMAL size category, a 7x7 minimum, an ENTRANCE_SP
// cell (retried until it has a non-wall neighbour and no mob), a 3x3 QuestExit
// visual and a BRANCH_ENTRANCE transition. Afterwards the Blacksmith quest
// type decides the decorations (Crystal: crystal veins; Gnoll: doors sealed
// and boulders; Fungi: nothing extra).
//
// BASE CLASS NOTE -- CaveRoom and its PatchRoom parent are NOT ported in this
// worktree (CaveRoom is an unported registry stub). MineCaveRoom, declared
// here, is the C++ replacement for exactly those two base bodies: CaveRoom's
// size/geometry table, fill/clustering/ensurePath/cleanEdges and
// paint(Level) (fill the room, regular doors, generate a Patch, fill it with
// WALL). It derives from the ported StandardRoom. MineEntrance and the other
// mine rooms in this wave derive from it. When CaveRoom lands, this helper
// should be deleted and the rooms re-based on it; the behaviour is Java's.
//
// QUEST-TYPE SEAM: Blacksmith is not ported (Wave 32A), so
// Blacksmith.Quest.Type() has no C++ source. MineQuest is the documented
// function-pointer seam for exactly that static read (the port's established
// pattern, Level.h's CharLargeCheck): the default refuses loudly, and a test
// or a future Blacksmith port installs the real provider.
//
// PORTED:
//   * sizeCatProbs {1,0,0}, minWidth/minHeight max(super, 7), isEntrance();
//   * paint()'s entrance search (random(3) retry loop with the 7x7 shortcut),
//     ENTRANCE_SP plus the NEIGHBOURS8 EMPTY_SP ring, the QuestExit visual,
//     and the BRANCH_ENTRANCE transition (depth, 0, BRANCH_EXIT);
//   * the Crystal branch (width*height/2 crystal veins on non-wall cells),
//     the Gnoll branch (regular doors sealed to WALL with 1/10 EMPTY and
//     locked, boulder/decoration distance field) and the Fungi/no-quest case
//     (nothing extra) -- driven by the MineQuest seam.
//
// GUARDED:
//   * MineQuest::type() with no provider installed (Blacksmith unported).
//   * The QuestExit visual's create()/image() need Assets and the noosa
//     tilemap layer; the class itself (tile size 3x3, name/desc messages) is
//     ported and registered, and the inherited create() refuses while texture
//     is null.
#pragma once

#include <array>
#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class Level;

namespace rooms {
namespace quest {

// Java: Blacksmith.Quest.Type() (:103, :111). Blacksmith is unported, so the
// value is provided through a seam; see the header note.
class MineQuest {
public:
	// Java: Blacksmith.Quest's constants CRYSTAL, GNOLL, FUNGI.
	enum class Type {
		NONE = 0,
		CRYSTAL = 1,
		GNOLL = 2,
		FUNGI = 3,
	};

	using TypeFn = Type (*)();

	// Installs the provider; nullptr restores the refusing default.
	static void setTypeFn(TypeFn fn);
	static TypeFn typeFn();

	// Reads the quest type. Without a provider this refuses loudly, naming
	// Blacksmith::Quest.
	static Type type();

private:
	static TypeFn typeFn_;
};

// C++ replacement for the unported CaveRoom -> PatchRoom -> StandardRoom
// chain. See the header note.
class MineCaveRoom : public standard::StandardRoom {
public:
	MineCaveRoom();

	// Java: CaveRoom.minWidth/minHeight = max(5, super) (:36-43).
	int minWidth() const override;
	int minHeight() const override;

	// Java: CaveRoom.sizeCatProbs() (:31-33). Concrete mine rooms override.
	std::array<float, 3> sizeCatProbs() const override;

protected:
	// Java: PatchRoom's abstract hooks, with CaveRoom's bodies
	// (:46-68). Protected exactly like Java.
	virtual float fill() const;
	virtual int clustering() const;
	virtual bool ensurePath() const;
	virtual bool cleanEdges() const;

	// Java: CaveRoom.paint(Level) (:71-80) -- fill WALL, fill 1 EMPTY,
	// regular doors, setupPatch, fillPatch(WALL).
	void paintCaveBase(Level& level);

	// The block Java repeats verbatim in MineEntrance/MineGiantRoom/
	// MineLargeRoom/MineSmallRoom (MineEntrance.java:114-123 and siblings):
	// every REGULAR connection to a non-secret room has a 9/10 chance to
	// become EMPTY, otherwise WALL, and its type is then locked.
	void sealMineDoors();

	// Java: ArrayList<Door> doors = new ArrayList<>();
	//       for (Door d : connected.values()) if (d.type == WALL) doors.add(d);
	// (MineEntrance.java:125-130 and siblings). Shared for the same reason.
	spd::ArrayList<spd::Ref<Room::Door>> wallDoors() const;

private:
	void setupPatch(Level& level);
	void fillPatch(Level& level, int terrain);
	void cleanDiagonalEdges();
	int xyToPatchCoords(int x, int y) const;

	// Java: PatchRoom.patch (boolean[]).
	spd::game::com::watabou::utils::BoolArray patch_;
};

class MineEntrance : public MineCaveRoom {
public:
	MineEntrance();
	~MineEntrance() override = default;

	// Java: @Override public float[] sizeCatProbs() (:47-50) -- always NORMAL.
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minWidth() (:52-55) / minHeight() (:57-60)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isEntrance() (:62-65)
	bool isEntrance() const override;

	// Java: @Override public void paint(Level level) (:67-150)
	void paint(Level& level) override;

	const char* javaClassName() const override;

	// Java: public static class QuestExit extends CustomTilemap (:152-192)
	class QuestExit : public tiles::CustomTilemap {
	public:
		QuestExit();
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x,
		                                                     int y);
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
