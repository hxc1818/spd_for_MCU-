// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.painters.
// Painter (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   Painter.java (187 lines)
//
// WHAT THIS IS: the static tile-painting helpers every room's paint(Level)
// uses -- set() and the fill family -- plus the abstract painter contract.
// Concrete painters (RegularPainter, ...) are NOT ported: they need Builder,
// the whole room family and Generate, which are not in this pilot.
//
// THE ROOM OVERLOADS ARE LOAD-BEARING
//   Java's Painter.fill(Level, Rect, ...) calls rect.width()/height() virtually,
//   so passing a Room paints Room.width() (= Rect.width()+1, the inclusive
//   edge) rows/columns. The ported Rect's width()/height() are NON-virtual
//   (Rect.h documents that decision), so a Room passed as `const Rect&` would
//   silently paint one row and one column too few. Every Rect-taking helper
//   therefore has a Room overload that uses Room's inclusive size. A call with
//   a *Room* static type picks it; a call through a Rect& that happens to refer
//   to a Room cannot (no RTTI) -- do not slice rooms through Rect&.
//
// JAVA SEMANTICS PRESERVED
//   * Arrays.fill(map, from, to, value) checks IllegalArgumentException
//     (from > to) before ArrayIndexOutOfBoundsException, and every write goes
//     straight to level.map (no flag-map update; callers run buildFlagMaps).
//   * int arithmetic wraps (Painter.java computes positions as ints).
//   * Math.round(float) is floor(x+0.5) with Java's saturation/NaN rules.
//   * fillEllipse uses double math and Math.round(double) (a long), exactly as
//     written.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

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

// Java: import ...levels.rooms.Room;
using rooms::Room;

class Painter {
public:
	Painter() = default;
	virtual ~Painter() = default;

	// Java: public abstract boolean paint(Level level, ArrayList<Room> rooms);
	// (:38). The room list is non-owning pointers; no concrete painter is
	// ported yet.
	virtual bool paint(Level& level, spd::ArrayList<Room*>& rooms) = 0;

	// Java: public static void set(Level level, int cell, int value) (:42-44)
	static void set(Level& level, int cell, int value);
	// Java: public static void set(Level level, int x, int y, int value)
	// (:46-48)
	static void set(Level& level, int x, int y, int value);
	// Java: public static void set(Level level, Point p, int value) (:50-52)
	static void set(Level& level, const spd::game::com::watabou::utils::Point& p,
	                int value);

	// Java: public static void fill(Level level, int x, int y, int w, int h,
	//                               int value) (:54-62)
	static void fill(Level& level, int x, int y, int w, int h, int value);

	// Java: public static void fill(Level level, Rect rect, int value)
	// (:64-66), fill(Level, Rect, int m, int value) (:68-70) and
	// fill(Level, Rect, int l, int t, int r, int b, int value) (:72-74).
	static void fill(Level& level, const spd::game::com::watabou::utils::Rect& rect,
	                 int value);
	static void fill(Level& level, const spd::game::com::watabou::utils::Rect& rect,
	                 int m, int value);
	static void fill(Level& level, const spd::game::com::watabou::utils::Rect& rect,
	                 int l, int t, int r, int b, int value);

	// Room overloads: Java dispatches Room's overridden width()/height()
	// through the Rect parameter; these keep that behaviour. See the note.
	static void fill(Level& level, const Room& rect, int value);
	static void fill(Level& level, const Room& rect, int m, int value);
	static void fill(Level& level, const Room& rect, int l, int t, int r, int b,
	                 int value);

	// Java: public static void drawLine(Level level, Point from, Point to,
	//                                   int value) (:76-98)
	static void drawLine(Level& level,
	                     const spd::game::com::watabou::utils::Point& from,
	                     const spd::game::com::watabou::utils::Point& to,
	                     int value);

	// Java: public static void fillEllipse(Level level, Rect rect, int value)
	// (:100-102), fillEllipse(Level, Rect, int m, int value) (:104-106) and
	// fillEllipse(Level, int x, int y, int w, int h, int value) (:108-139).
	static void fillEllipse(Level& level,
	                        const spd::game::com::watabou::utils::Rect& rect,
	                        int value);
	static void fillEllipse(Level& level,
	                        const spd::game::com::watabou::utils::Rect& rect,
	                        int m, int value);
	static void fillEllipse(Level& level, int x, int y, int w, int h, int value);
	static void fillEllipse(Level& level, const Room& rect, int value);
	static void fillEllipse(Level& level, const Room& rect, int m, int value);

	// Java: public static void fillDiamond(Level level, Rect rect, int value)
	// (:141-143), fillDiamond(Level, Rect, int m, int value) (:145-147) and
	// fillDiamond(Level, int x, int y, int w, int h, int value) (:149-162).
	static void fillDiamond(Level& level,
	                        const spd::game::com::watabou::utils::Rect& rect,
	                        int value);
	static void fillDiamond(Level& level,
	                        const spd::game::com::watabou::utils::Rect& rect,
	                        int m, int value);
	static void fillDiamond(Level& level, int x, int y, int w, int h, int value);
	static void fillDiamond(Level& level, const Room& rect, int value);
	static void fillDiamond(Level& level, const Room& rect, int m, int value);

	// Java: public static Point drawInside(Level level, Room room, Point from,
	//                                      int n, int value) (:164-186)
	static spd::game::com::watabou::utils::Point drawInside(
		Level& level, Room& room,
		const spd::game::com::watabou::utils::Point& from, int n, int value);
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
