// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room
// (SPN v4.0.3). See Room.h for the representation decisions and pilot scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {

using spd::game::com::watabou::utils::Node;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB. Same local helpers as
// Point.h/Rect.h. (Named javaAdd/javaSub: Rect has private wrapAdd/wrapSub
// members and unqualified lookup inside a member would find those first.)
int32_t javaAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t javaSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}

// Java's `(left + right) / 2` int division: truncation toward zero is C++'s
// `/` too, and 2 can never be zero or -1, so only the addition needs wrapping.
int32_t javaHalf(int32_t sum) {
	return sum / 2;
}

// Room's own loop bounds are inclusive of right/bottom (Room.java:311-315 and
// the three siblings). Guard against an inverted/empty rect and stop at the
// inclusive bound instead of testing `i <= right` forever at INT_MAX.
template <class CanPlace>
spd::ArrayList<Point> collectPoints(int left, int top, int right, int bottom,
                                   CanPlace canPlace) {
	spd::ArrayList<Point> points;
	if (right < left || bottom < top) {
		return points;
	}
	for (int i = left;; i++) {
		for (int j = top;; j++) {
			const Point p(i, j);
			if (canPlace(p)) points.add(p);
			if (j == bottom) break;
		}
		if (i == right) break;
	}
	return points;
}

}  // namespace

// ---------------------------------------------------------------------------
// Room::Door (Room.java:442-487)
// ---------------------------------------------------------------------------

const std::array<const char*, 10> Room::Door::TYPE_NAMES = {
	"EMPTY", "TUNNEL", "WATER", "REGULAR", "UNLOCKED",
	"HIDDEN", "BARRICADE", "LOCKED", "CRYSTAL", "WALL"};

Room::Door::Door() : Point() {}

Room::Door::Door(const Point& p) : Point(p) {}

Room::Door::Door(int x, int y) : Point(x, y) {}

// Java: public void lockTypeChanges(boolean lock) (:462-464)
void Room::Door::lockTypeChanges(bool lock) {
	typeLocked = lock;
}

// Java: public void set(Type type) (:466-470)
//   if (!typeLocked && type.compareTo(this.type) > 0) this.type = type;
// Enum.compareTo is ordinal comparison, and a door's type only ever increases.
void Room::Door::set(Type type) {
	if (!typeLocked &&
	    static_cast<int>(type) > static_cast<int>(this->type)) {
		this->type = type;
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:472-478)
void Room::Door::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt("x", x);
	bundle.putInt("y", y);
	bundle.putEnum("type", TYPE_NAMES.data(), static_cast<int>(type));
	bundle.putBool("type_locked", typeLocked);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:480-486)
void Room::Door::restoreFromBundle(spd::Bundle& bundle) {
	x = bundle.getInt("x");
	y = bundle.getInt("y");
	type = static_cast<Type>(
		bundle.getEnum("type", TYPE_NAMES.data(),
		               static_cast<int>(TYPE_NAMES.size())));
	typeLocked = bundle.getBoolean("type_locked");
}

const char* Room::Door::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room$Door";
}

// ---------------------------------------------------------------------------
// Construction and copy-set (Room.java:45-67)
// ---------------------------------------------------------------------------

// Java: public Room() { super(); }
Room::Room() : Rect() {}

// Java: public Room(Rect other) { super(other); }
Room::Room(const Rect& other) : Rect(other) {}

// Java: public Room set(Room other) (:53-67)
//
// Java would throw ConcurrentModificationException when other == this (it adds
// to the very list it iterates); the port rejects that case loudly instead of
// walking into undefined behaviour.
Room& Room::set(Room& other) {
	SPD_ASSERT(&other != this, "Room::set(self) is the Java CME case");
	Rect::set(other);

	for (Room* r : other.neigbours.vec()) {
		neigbours.add(r);
		r->neigbours.remove(&other);
		r->neigbours.add(this);
	}

	for (const auto& entry : other.connected.entries()) {
		Room* r = entry.key;
		const spd::Ref<Door> d = entry.value;
		r->connected.remove(&other);
		r->connected.put(this, d);
		connected.put(r, d);
	}

	return *this;
}

// ---------------------------------------------------------------------------
// Spatial logic (Room.java:74-163)
// ---------------------------------------------------------------------------

int Room::minWidth() const { return -1; }
int Room::maxWidth() const { return -1; }
int Room::minHeight() const { return -1; }
int Room::maxHeight() const { return -1; }

// Java: public boolean setSize() (:82-84)
bool Room::setSize() {
	return setSize(minWidth(), maxWidth(), minHeight(), maxHeight());
}

// Java: public boolean forceSize(int w, int h) (:86-88)
bool Room::forceSize(int w, int h) {
	return setSize(w, w, h, h);
}

// Java: public boolean setSizeWithLimit(int w, int h) (:90-102)
bool Room::setSizeWithLimit(int w, int h) {
	if (w < minWidth() || h < minHeight()) {
		return false;
	}
	setSize();
	if (width() > w || height() > h) {
		resize(spd::Math::min(width(), w) - 1,
		       spd::Math::min(height(), h) - 1);
	}
	return true;
}

// Java: protected boolean setSize(int minW, int maxW, int minH, int maxH)
// (:104-118)
bool Room::setSize(int minW, int maxW, int minH, int maxH) {
	if (minW < minWidth() || maxW > maxWidth() || minH < minHeight() ||
	    maxH > maxHeight() || minW > maxW || minH > maxH) {
		return false;
	}
	// Java evaluates the two NormalIntRange draws left-to-right (width, then
	// height); C++ argument evaluation order is unspecified, so hoist.
	const int w = Random::NormalIntRange(minW, maxW) - 1;
	const int h = Random::NormalIntRange(minH, maxH) - 1;
	resize(w, h);
	return true;
}

// Java: public Point pointInside(Point from, int n) (:120-132)
Point Room::pointInside(const Point& from, int n) const {
	Point step(from);
	if (from.x == left) {
		step.offset(+n, 0);
	} else if (from.x == right) {
		step.offset(-n, 0);
	} else if (from.y == top) {
		step.offset(0, +n);
	} else if (from.y == bottom) {
		step.offset(0, -n);
	}
	return step;
}

// Java: @Override public int width() { return super.width()+1; } (:135-138)
int Room::width() const {
	return javaAdd(Rect::width(), 1);
}

// Java: @Override public int height() { return super.height()+1; } (:140-143)
int Room::height() const {
	return javaAdd(Rect::height(), 1);
}

// Java: public Point random() (:145-147)
Point Room::random() {
	return random(1);
}

// Java: public Point random(int m) (:149-152)
//   new Point(Random.IntRange(left+m, right-m),
//             Random.IntRange(top+m, bottom-m));
Point Room::random(int m) {
	// Java evaluates the x argument before the y argument; C++ does not.
	const int x = Random::IntRange(javaAdd(left, m), javaSub(right, m));
	const int y = Random::IntRange(javaAdd(top, m), javaSub(bottom, m));
	return Point(x, y);
}

// Java: public boolean inside(Point p) (:154-157)
bool Room::inside(const Point& p) const {
	return p.x > left && p.y > top && p.x < right && p.y < bottom;
}

// Java: @Override public Point center() (:159-163)
Point Room::center() const {
	// Java evaluates the x expression (including its Random.Int(2)) fully
	// before the y expression; hoist for the same draw order.
	const bool oddW = (javaSub(right, left) % 2) == 1;
	int cx = javaHalf(javaAdd(left, right));
	if (oddW) cx = javaAdd(cx, Random::Int(2));

	const bool oddH = (javaSub(bottom, top) % 2) == 1;
	int cy = javaHalf(javaAdd(top, bottom));
	if (oddH) cy = javaAdd(cy, Random::Int(2));

	return Point(cx, cy);
}

// ---------------------------------------------------------------------------
// Connection logic (Room.java:174-290)
// ---------------------------------------------------------------------------

// Java: public int minConnections(int direction) (:174-177)
int Room::minConnections(int direction) const {
	if (direction == ALL) return 1;
	return 0;
}

// Java: public int curConnections(int direction) (:179-194)
int Room::curConnections(int direction) const {
	if (direction == ALL) {
		return connected.size();
	}
	int total = 0;
	for (const auto& entry : connected.entries()) {
		const Rect i = intersect(*entry.key);
		if (direction == LEFT && i.width() == 0 && i.left == left) {
			total++;
		} else if (direction == TOP && i.height() == 0 && i.top == top) {
			total++;
		} else if (direction == RIGHT && i.width() == 0 && i.right == right) {
			total++;
		} else if (direction == BOTTOM && i.height() == 0 &&
		           i.bottom == bottom) {
			total++;
		}
	}
	return total;
}

// Java: public int remConnections(int direction) (:196-199)
int Room::remConnections(int direction) const {
	if (curConnections(ALL) >= maxConnections(ALL)) {
		return 0;
	}
	return maxConnections(direction) - curConnections(direction);
}

// Java: public int maxConnections(int direction) (:201-204)
int Room::maxConnections(int direction) const {
	if (direction == ALL) return 16;
	return 4;
}

// Java: public boolean canConnect(Point p) (:206-210)
// Point must be along exactly one edge, no corners.
bool Room::canConnect(const Point& p) const {
	return (p.x == left || p.x == right) != (p.y == top || p.y == bottom);
}

// Java: public boolean canConnect(int direction) (:212-215)
bool Room::canConnect(int direction) const {
	return remConnections(direction) > 0;
}

// Java: public boolean canConnect(Room r) (:217-245)
bool Room::canConnect(Room& r) const {
	if ((isExit() && r.isEntrance()) || (isEntrance() && r.isExit())) {
		// entrance and exit rooms cannot directly connect
		return false;
	}

	const Rect i = intersect(r);

	bool foundPoint = false;
	for (const Point& p : i.getPoints()) {
		if (canConnect(p) && r.canConnect(p)) {
			foundPoint = true;
			break;
		}
	}
	if (!foundPoint) return false;

	if (i.width() == 0 && i.left == left) {
		return canConnect(LEFT) && r.canConnect(RIGHT);
	} else if (i.height() == 0 && i.top == top) {
		return canConnect(TOP) && r.canConnect(BOTTOM);
	} else if (i.width() == 0 && i.right == right) {
		return canConnect(RIGHT) && r.canConnect(LEFT);
	} else if (i.height() == 0 && i.bottom == bottom) {
		return canConnect(BOTTOM) && r.canConnect(TOP);
	}
	return false;
}

// Java: public boolean canMerge(Level l, Room other, Point p, int mergeTerrain)
// (:247-249) -- false in the base class.
bool Room::canMerge(Level& l, Room& other, const Point& p, int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return false;
}

// Java: public void merge(Level l, Room other, Rect merge, int mergeTerrain)
// (:251-254)
void Room::merge(Level& l, Room& other, const Rect& merge, int mergeTerrain) {
	(void)other;
	Painter::fill(l, merge, mergeTerrain);
}

// Java: public boolean addNeigbour(Room other) (:256-268)
bool Room::addNeigbour(Room& other) {
	if (neigbours.contains(&other)) {
		return true;
	}

	const Rect i = intersect(other);
	if ((i.width() == 0 && i.height() >= 2) ||
	    (i.height() == 0 && i.width() >= 2)) {
		neigbours.add(&other);
		other.neigbours.add(this);
		return true;
	}
	return false;
}

// Java: public boolean connect(Room room) (:270-279)
bool Room::connect(Room& room) {
	if ((neigbours.contains(&room) || addNeigbour(room)) &&
	    !connected.containsKey(&room) && canConnect(room) &&
	    room.canConnect(*this)) {
		connected.put(&room, spd::Ref<Door>());
		room.connected.put(this, spd::Ref<Door>());
		return true;
	}
	return false;
}

// Java: public void clearConnections() (:281-290)
void Room::clearConnections() {
	for (Room* r : neigbours.vec()) {
		r->neigbours.remove(this);
	}
	neigbours.clear();
	for (Room* r : connected.keySet()) {
		r->connected.remove(this);
	}
	connected.clear();
}

// Java: public boolean isEntrance() (:292-294)
bool Room::isEntrance() const {
	return false;
}

// Java: public boolean isExit() (:296-298)
bool Room::isExit() const {
	return false;
}

// Java's `instanceof Room` is true for every Room object. The class-name test
// is the -fno-rtti stand-in for instanceof; derived categories extend the
// chain with their own names (Room.h).
bool Room::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(
	           javaClassName,
	           "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room") ==
	       0;
}

// ---------------------------------------------------------------------------
// Painter logic (Room.java:305-382)
// ---------------------------------------------------------------------------

// Java: public boolean canPlaceWater(Point p) (:305-307)
bool Room::canPlaceWater(const Point& p) const {
	(void)p;
	return true;
}

// Java: public final ArrayList<Point> waterPlaceablePoints() (:309-318)
spd::ArrayList<Point> Room::waterPlaceablePoints() const {
	return collectPoints(left, top, right, bottom,
	                     [this](const Point& p) { return canPlaceWater(p); });
}

// Java: public boolean canPlaceGrass(Point p) (:321-323)
bool Room::canPlaceGrass(const Point& p) const {
	(void)p;
	return true;
}

// Java: public final ArrayList<Point> grassPlaceablePoints() (:325-334)
spd::ArrayList<Point> Room::grassPlaceablePoints() const {
	return collectPoints(left, top, right, bottom,
	                     [this](const Point& p) { return canPlaceGrass(p); });
}

// Java: public boolean canPlaceTrap(Point p) (:337-339)
bool Room::canPlaceTrap(const Point& p) const {
	(void)p;
	return true;
}

// Java: public final ArrayList<Point> trapPlaceablePoints() (:341-350)
spd::ArrayList<Point> Room::trapPlaceablePoints() const {
	return collectPoints(left, top, right, bottom,
	                     [this](const Point& p) { return canPlaceTrap(p); });
}

// Java: public boolean canPlaceItem(Point p, Level l) (:353-355)
bool Room::canPlaceItem(const Point& p, Level& l) const {
	(void)l;
	return inside(p);
}

// Java: public final ArrayList<Point> itemPlaceablePoints(Level l) (:357-366)
spd::ArrayList<Point> Room::itemPlaceablePoints(Level& l) const {
	return collectPoints(left, top, right, bottom,
	                     [this, &l](const Point& p) { return canPlaceItem(p, l); });
}

// Java: public boolean canPlaceCharacter(Point p, Level l) (:369-371)
bool Room::canPlaceCharacter(const Point& p, Level& l) const {
	(void)l;
	return inside(p);
}

// Java: public final ArrayList<Point> charPlaceablePoints(Level l) (:373-382)
spd::ArrayList<Point> Room::charPlaceablePoints(Level& l) const {
	return collectPoints(
		left, top, right, bottom,
		[this, &l](const Point& p) { return canPlaceCharacter(p, l); });
}

// ---------------------------------------------------------------------------
// Graph.Node interface (Room.java:387-419)
// ---------------------------------------------------------------------------

int Room::distance() const {
	return distance_;
}

void Room::distance(int value) {
	distance_ = value;
}

int Room::price() const {
	return price_;
}

void Room::price(int value) {
	price_ = value;
}

// Java: public Collection<Room> edges() (:407-419)
// Only doors that are EMPTY, TUNNEL, UNLOCKED or REGULAR count as edges for
// path building; locked/blocked/hidden doors are ignored.
void Room::edges(spd::ArrayList<Node*>& out) const {
	for (const auto& entry : connected.entries()) {
		const spd::Ref<Door>& d = entry.value;
		if (d == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"Room::edges(): connected room has no Door yet (Room.java:413)");
		}
		if (d->type == Door::Type::EMPTY || d->type == Door::Type::TUNNEL ||
		    d->type == Door::Type::UNLOCKED ||
		    d->type == Door::Type::REGULAR) {
			out.add(entry.key);
		}
	}
}

// ---------------------------------------------------------------------------
// Save format (Room.java:421-440)
// ---------------------------------------------------------------------------

// Java: @Override public void storeInBundle(Bundle bundle) (:421-427)
void Room::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt("left", left);
	bundle.putInt("top", top);
	bundle.putInt("right", right);
	bundle.putInt("bottom", bottom);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:429-435)
void Room::restoreFromBundle(spd::Bundle& bundle) {
	left = bundle.getInt("left");
	top = bundle.getInt("top");
	right = bundle.getInt("right");
	bottom = bundle.getInt("bottom");
}

// Java: public void onLevelLoad(Level level) (:438-440) -- does nothing.
void Room::onLevelLoad(Level& level) {
	(void)level;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kDoorRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room$Door",
	Room::Door);

}  // namespace

}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
