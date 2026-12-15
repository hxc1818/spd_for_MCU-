// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.effects
// .CellEmitter (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   CellEmitter.java
//
// WHAT THIS IS: the cell-space convenience constructors for particle
// emitters. Each helper converts a level cell to world pixels with
// DungeonTilemap.tileToWorld and positions a freshly recycled Emitter:
//   floor  -- the whole tile square (x, y, SIZE, SIZE)
//   get    -- same window, but from the regular emitters group
//   center -- a point at the tile centre (width/height 0)
//   bottom -- the bottom edge of the tile (x, y + SIZE, SIZE, 0)
//
// PORT NOTES
//   * GameScene keeps Java's null-scene guard, so the helpers return nullptr
//     when no GameScene is active (Java would return a null Emitter and the
//     next pos() would NPE). Callers must check, as with any ported factory.
//   * The returned Emitter is owned by the scene's effects Group; the pointer
//     is borrowed, exactly like Java's pooled reference.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class CellEmitter {
public:
	// Java: public static Emitter floor( int cell ) (:31-39)
	static watabou::noosa::particles::Emitter* floor(int cell);

	// Java: public static Emitter get( int cell ) (:41-49)
	static watabou::noosa::particles::Emitter* get(int cell);

	// Java: public static Emitter center( int cell ) (:51-59)
	static watabou::noosa::particles::Emitter* center(int cell);

	// Java: public static Emitter bottom( int cell ) (:61-69)
	static watabou::noosa::particles::Emitter* bottom(int cell);
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
