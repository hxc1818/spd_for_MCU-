// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.Door
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   features/Door.java (60 lines)
//
// WHAT THIS IS: the two terrain transitions of a door. enter() turns a closed
// DOOR into OPEN_DOOR as a character walks onto it, and leave() closes it again
// when the last character steps off (unless an item heap shares the cell).
// Both update the level flags through Level.set and refresh the render map via
// GameScene.updateMap, then Dungeon.observe when the cell is in the hero's
// field of view.
//
// PORTED IN FULL (logic identical):
//   * enter(): Level.set(pos, OPEN_DOOR), GameScene.updateMap(pos), and the
//     heroFOV -> Dungeon.observe branch;
//   * leave(): the Actor.chars() count at pos, the heap/one-char guard, the
//     DOOR restore and the heroFOV -> Dungeon.observe branch.
//
// OMITTED (no game state): Sample.INSTANCE.play(Assets.Sounds.OPEN) is audio
// only, and there is no audio backend in the headless port.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace features {

class Door {
public:
	// The dotted Java name, for messages and tests.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.features.Door";

	// Java: public static void enter( int pos ) (:34-42)
	static void enter(int pos);

	// Java: public static void leave( int pos ) (:44-57)
	static void leave(int pos);
};

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
