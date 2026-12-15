// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.Door
// (SPN v4.0.3), implementation. Door.h owns the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"

#include <cstddef>
#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace features {

namespace {

// Java dereferences Dungeon.level directly (NPE when null); the port refuses
// loudly instead of touching a null Ref.
Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(Level& level, int pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, pos, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java: public static void enter( int pos ) (:34-42)
void Door::enter(int pos) {
	Level::set(pos, Terrain::OPEN_DOOR);
	scenes::GameScene::updateMap(pos);

	Level& level = currentLevel("Door::enter");
	if (heroFovAt(level, pos, "Door::enter")) {
		Dungeon::observe();
		// Java: Sample.INSTANCE.play(Assets.Sounds.OPEN); -- audio only, and
		// the headless port has no audio backend.
	}
}

// Java: public static void leave( int pos ) (:44-57)
void Door::leave(int pos) {
	int chars = 0;
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		if (actor->charPos() == pos) {
			chars++;
		}
	}

	Level& level = currentLevel("Door::leave");
	// door does not shut if anything else is also on it
	if (level.heaps.get(pos) == nullptr && chars <= 1) {
		Level::set(pos, Terrain::DOOR);
		scenes::GameScene::updateMap(pos);
		if (heroFovAt(level, pos, "Door::leave")) {
			Dungeon::observe();
		}
	}
}

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
