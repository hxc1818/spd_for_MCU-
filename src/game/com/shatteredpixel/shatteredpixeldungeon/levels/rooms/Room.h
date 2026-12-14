// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   Room.java (488 lines)
//
// WHAT THIS IS: the room base class of level generation. A Room is a Rect that
// is INCLUSIVE of its right/bottom edges (width() == Rect::width()+1), a
// Graph.Node (the room-connection graph the builders walk) and a Bundlable
// (RegularLevel saves its rooms). It also owns the nested Door type, which is
// the mutable edge object shared by the two rooms a door connects.
//
// PILOT SCOPE (docs/PORTING.md): this is the hand-ported Room foundation.
// The concrete rooms built on it are standard.exit.ExitRoom plus the
// generated standard rooms (EmptyRoom, CircleWallRoom, SkullsRoom) and the
// hand-ported CirclePitRoom; StandardRoom's size-category generator is
// ported alongside. Every other room class stays an unported registry stub,
// and the two family entry points (StandardRoom::createRoom /
// ExitRoom::createExit) are loud refusals naming the missing concrete
// classes rather than silently picking a room.
//
// REPRESENTATION DECISIONS
//   * Java's `ArrayList<Room> neigbours` and `LinkedHashMap<Room,Door>
//     connected` hold *references to shared room objects*. Rooms are owned by
//     the level's room list, so the graph edges are non-owning Room* (a
//     Ref<Room> would make the mutual neighbour/connection links a
//     shared_ptr cycle, which the ownership model forbids). Door values ARE
//     Ref<Door>: the same Door object is stored in both rooms' maps, exactly
//     like Java's shared reference, and a null Ref is Java's null.
//   * Java's `distance`/`price` FIELDS collide with Graph.Node's
//     distance()/price() METHODS in C++ (one scope cannot hold both). The
//     fields are distance_/price_; the methods keep Java's names. Same rule
//     Level applied to width/height.
//   * `width()`, `height()`, `inside(Point)` and `center()` SHADOW Rect's
//     non-virtual members (Java overrides them). Called through a Room they
//     are exact; called through a Rect& they are not -- see Rect.h and
//     Painter.h, which provides Room overloads for exactly that reason.
//   * `Room::set(Room)` is Java's covariant override of `Rect::set(Rect)`.
//     In C++ the different parameter type makes it an OVERLOAD; calling
//     set(room) on a Room picks it, calling set(rect) through a Rect& picks
//     Rect's. The Java self-assignment case (which throws
//     ConcurrentModificationException because it mutates the list it
//     iterates) is rejected loudly instead of being undefined behaviour.
//   * `Door::type` is an enum class and the enum-with-data problem does not
//     arise here; Door's `typeLocked` stays private like Java.
//
// NOT PORTED HERE
//   * Most of the entrance/exit variants and the concrete special/secret
//     rooms: registry stubs. RegularLevel::initRooms() falls back to the base
//     EntranceRoom/ExitRoom when a variant is unported, and
//     StandardRoom::createRoom() aborts when its Java table selects an
//     unported room.
//   * The build/connection layer that now exists: Builder (with Loop,
//     FigureEight, Line and Branches), ConnectionRoom and its six concrete
//     rooms, RegularLevel, RegularPainter, and Generator (items). The room
//     family is still the bottleneck for a full level, not the pipeline.
//   * EntranceRoom::paint needs Document/Guidebook/Level::drop, which are
//     unported; ExitRoom was chosen as the least dependent pilot.
#pragma once

#include <array>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "game/com/watabou/utils/Graph.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

class Level;

namespace rooms {

class Room : public spd::game::com::watabou::utils::Rect,
             public spd::game::com::watabou::utils::Node,
             public spd::Bundlable {
public:
	// Java: public static class Door extends Point implements Bundlable
	// (Room.java:442-487). A door is the mutable edge shared by the two rooms
	// it connects; `type` only ever increases (set() compares ordinals).
	class Door : public spd::game::com::watabou::utils::Point,
	             public spd::Bundlable {
	public:
		// Java: public enum Type { EMPTY, TUNNEL, WATER, REGULAR, UNLOCKED,
		//                          HIDDEN, BARRICADE, LOCKED, CRYSTAL, WALL; }
		// (:444-446). The ORDER is the save format and the meaning of set().
		enum class Type {
			EMPTY = 0,
			TUNNEL = 1,
			WATER = 2,
			REGULAR = 3,
			UNLOCKED = 4,
			HIDDEN = 5,
			BARRICADE = 6,
			LOCKED = 7,
			CRYSTAL = 8,
			WALL = 9,
		};

		// Java's Type.values() names, declaration order, for Bundle get/putEnum.
		static const std::array<const char*, 10> TYPE_NAMES;

		// Java: public Type type = Type.EMPTY; (:447)
		Type type = Type::EMPTY;

		// Java: public Door() (:449-450), Door(Point p) (:452-454),
		// Door(int x, int y) (:456-458)
		Door();
		explicit Door(const spd::game::com::watabou::utils::Point& p);
		Door(int x, int y);

		// Java: public void lockTypeChanges(boolean lock) (:462-464)
		void lockTypeChanges(bool lock);

		// Java: public void set(Type type) (:466-470)
		//   if (!typeLocked && type.compareTo(this.type) > 0) this.type = type;
		void set(Type type);

		// Java: @Override storeInBundle (:472-478)
		void storeInBundle(spd::Bundle& bundle) const override;
		// Java: @Override restoreFromBundle (:480-486)
		void restoreFromBundle(spd::Bundle& bundle) override;

		// Dotted Java name, identical to the registry key.
		const char* javaClassName() const override;

	private:
		// Java: private boolean typeLocked = false; (:460)
		bool typeLocked = false;
	};

	// Java: connection direction constants (:168-172).
	static constexpr int ALL = 0;
	static constexpr int LEFT = 1;
	static constexpr int TOP = 2;
	static constexpr int RIGHT = 3;
	static constexpr int BOTTOM = 4;

	// Java: public ArrayList<Room> neigbours = new ArrayList<>(); (:39)
	// (the typo is Java's). Non-owning: the level owns its rooms.
	spd::ArrayList<Room*> neigbours;

	// Java: public LinkedHashMap<Room, Door> connected = new LinkedHashMap<>();
	// (:40). A null Ref is Java's null Door.
	spd::LinkedHashMap<Room*, spd::Ref<Door>> connected;

	// Java: public int distance; (:41) -- renamed, see the header note.
	int distance_ = 0;

	// Java: public int price = 1; (:42) -- renamed, see the header note.
	int price_ = 1;

	// Java: public Room() (:45-47)
	Room();
	// Java: public Room(Rect other) (:49-51)
	explicit Room(const spd::game::com::watabou::utils::Rect& other);

	// Rooms are identity objects (the graph links point at them); slicing a
	// Room into a base copy would silently break those links.
	Room(const Room&) = delete;
	Room& operator=(const Room&) = delete;

	~Room() override = default;

	// Java: public Room set(Room other) (:53-67). OVERLOADS Rect::set(Rect);
	// see the header note. Returns *this like Java returns this.
	//
	// A derived member named `set` hides every Rect::set overload in C++
	// (Java keeps inherited overloads in the same set), so the base ones are
	// re-exposed explicitly.
	using spd::game::com::watabou::utils::Rect::set;
	Room& set(Room& other);

	// ---------------------------------------------------- spatial logic
	// Java: public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:74-80) -- -1 means "unspecified" in the base class.
	virtual int minWidth() const;
	virtual int maxWidth() const;
	virtual int minHeight() const;
	virtual int maxHeight() const;

	// Java: public boolean setSize() (:82-84)
	bool setSize();
	// Java: public boolean forceSize(int w, int h) (:86-88)
	bool forceSize(int w, int h);
	// Java: public boolean setSizeWithLimit(int w, int h) (:90-102)
	bool setSizeWithLimit(int w, int h);

	// Java: public Point pointInside(Point from, int n) (:120-132)
	spd::game::com::watabou::utils::Point pointInside(
		const spd::game::com::watabou::utils::Point& from, int n) const;

	// Java: @Override public int width() (:135-138) -- inclusive right edge.
	int width() const;
	// Java: @Override public int height() (:140-143) -- inclusive bottom edge.
	int height() const;

	// Java: public Point random() (:145-147) / random(int m) (:149-152)
	spd::game::com::watabou::utils::Point random();
	spd::game::com::watabou::utils::Point random(int m);

	// Java: public boolean inside(Point p) (:154-157) -- strictly inside the
	// 1-tile perimeter (unlike Rect.inside).
	bool inside(const spd::game::com::watabou::utils::Point& p) const;

	// Java: @Override public Point center() (:159-163) -- note the `== 1`
	// parity test, the opposite of Rect.center's `== 0`.
	spd::game::com::watabou::utils::Point center() const;

	// ----------------------------------------------- connection logic
	// Java: public int minConnections(int direction) (:174-177)
	virtual int minConnections(int direction) const;

	// Java: public int curConnections(int direction) (:179-194)
	int curConnections(int direction) const;

	// Java: public int remConnections(int direction) (:196-199)
	int remConnections(int direction) const;

	// Java: public int maxConnections(int direction) (:201-204)
	virtual int maxConnections(int direction) const;

	// Java: public boolean canConnect(Point p) (:206-210)
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	// Java: public boolean canConnect(int direction) (:212-215)
	bool canConnect(int direction) const;

	// Java: public boolean canConnect(Room r) (:217-245)
	bool canConnect(Room& r) const;

	// Java: public boolean canMerge(Level l, Room other, Point p,
	//                               int mergeTerrain) (:247-249)
	virtual bool canMerge(Level& l, Room& other,
	                      const spd::game::com::watabou::utils::Point& p,
	                      int mergeTerrain);

	// Java: public void merge(Level l, Room other, Rect merge,
	//                         int mergeTerrain) (:251-254)
	virtual void merge(Level& l, Room& other,
	                   const spd::game::com::watabou::utils::Rect& merge,
	                   int mergeTerrain);

	// Java: public boolean addNeigbour(Room other) (:256-268)
	bool addNeigbour(Room& other);

	// Java: public boolean connect(Room room) (:270-279)
	bool connect(Room& room);

	// Java: public void clearConnections() (:281-290)
	void clearConnections();

	// Java: public boolean isEntrance() (:292-294) / isExit() (:296-298)
	virtual bool isEntrance() const;
	virtual bool isExit() const;

	// -------------------------------------------------- -fno-rtti type tests
	// Java's level painters test the room hierarchy with `instanceof`
	// (RegularPainter.java:127/213/236, CavesPainter.java:52,
	// PrisonPainter.java:67-73, MiningLevelPainter.java:72). RTTI is banned, so
	// each class answers by Java name for itself and its bases: the default
	// here is Java's `instanceof Room`, and StandardRoom extends the chain with
	// its own name. A future SpecialRoom/ConnectionRoom does the same when it
	// is ported; an unported class can never be the runtime class of an
	// object, so asking about it is correctly false.
	virtual bool isInstanceOf(const char* javaClassName) const;

	// ---------------------------------------------------- painter logic
	// Java: public abstract void paint(Level level); (:302)
	virtual void paint(Level& level) = 0;

	// Java: public boolean canPlaceWater(Point p) (:305-307)
	virtual bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const;
	// Java: public final ArrayList<Point> waterPlaceablePoints() (:309-318)
	spd::ArrayList<spd::game::com::watabou::utils::Point> waterPlaceablePoints() const;

	// Java: public boolean canPlaceGrass(Point p) (:321-323)
	virtual bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const;
	// Java: public final ArrayList<Point> grassPlaceablePoints() (:325-334)
	spd::ArrayList<spd::game::com::watabou::utils::Point> grassPlaceablePoints() const;

	// Java: public boolean canPlaceTrap(Point p) (:337-339)
	virtual bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const;
	// Java: public final ArrayList<Point> trapPlaceablePoints() (:341-350)
	spd::ArrayList<spd::game::com::watabou::utils::Point> trapPlaceablePoints() const;

	// Java: public boolean canPlaceItem(Point p, Level l) (:353-355)
	virtual bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                          Level& l) const;
	// Java: public final ArrayList<Point> itemPlaceablePoints(Level l)
	// (:357-366)
	spd::ArrayList<spd::game::com::watabou::utils::Point> itemPlaceablePoints(
		Level& l) const;

	// Java: public boolean canPlaceCharacter(Point p, Level l) (:369-371)
	virtual bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                               Level& l) const;
	// Java: public final ArrayList<Point> charPlaceablePoints(Level l)
	// (:373-382)
	spd::ArrayList<spd::game::com::watabou::utils::Point> charPlaceablePoints(
		Level& l) const;

	// ------------------------------------------------ Graph.Node interface
	// Java: public int distance() (:387-390) / distance(int) (:392-395)
	int distance() const override;
	void distance(int value) override;

	// Java: public int price() (:397-400) / price(int) (:402-405)
	int price() const override;
	void price(int value) override;

	// Java: public Collection<Room> edges() (:407-419). The interface returns
	// via an out-parameter; iteration order is the Java collection's.
	void edges(spd::ArrayList<spd::game::com::watabou::utils::Node*>& out)
		const override;

	// ------------------------------------------------------------ save
	// Java: @Override public void storeInBundle(Bundle) (:421-427)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle) (:429-435)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void onLevelLoad(Level level) (:438-440) -- does nothing
	// by default, exactly like Java (not a stub: the base body is empty).
	virtual void onLevelLoad(Level& level);

protected:
	// Java: protected boolean setSize(int minW, int maxW, int minH, int maxH)
	// (:104-118)
	bool setSize(int minW, int maxW, int minH, int maxH);
};

}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
