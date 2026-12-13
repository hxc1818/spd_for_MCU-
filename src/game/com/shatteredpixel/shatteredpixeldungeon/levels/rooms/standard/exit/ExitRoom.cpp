// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom
// (SPN v4.0.3). See ExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"

#include <cstdint>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java: @Override public int minWidth() { return Math.max(super.minWidth(),5); }
// (:39-42)
int ExitRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 5);
}

// Java: @Override public int minHeight() (:44-47)
int ExitRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 5);
}

// Java: @Override public boolean isExit() { return true; } (:49-52)
bool ExitRoom::isExit() const {
	return true;
}

// Java: public void paint(Level level) (:54-66)
void ExitRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"ExitRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	const int exit = level.pointToCell(random(2));
	Painter::set(level, exit, Terrain::EXIT);
	level.transitions.add(
		spd::makeRef<features::LevelTransition>(
			level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l) (:68-71)
bool ExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return Room::canPlaceCharacter(p, l) && l.pointToCell(p) != l.exit();
}

// Java: public static StandardRoom createExit() (:121-123)
StandardRoom* ExitRoom::createExit() {
	unportedMethod(
		"ExitRoom::createExit",
		"the concrete exit room table (WaterBridgeExitRoom, "
		"RegionDecoPatchExitRoom, RingExitRoom, ... 20 classes, all registry "
		"stubs), Dungeon.depth and Reflection");
}

const char* ExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom",
	ExitRoom);

}  // namespace

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
