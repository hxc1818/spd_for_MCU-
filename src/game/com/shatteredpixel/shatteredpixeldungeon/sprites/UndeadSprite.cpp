// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.UndeadSprite.
// See UndeadSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/UndeadSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstddef>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java dereferences Dungeon.level directly: a null level is its NPE.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool flagAt(const watabou::utils::BoolArray& flags, int cell,
            const char* where) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
		    "ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
		    where, cell, static_cast<int>(flags.size()));
	}
	return flags[static_cast<std::size_t>(cell)] != 0;
}

}  // namespace

// Java: public UndeadSprite() (:30-45)
UndeadSprite::UndeadSprite() {
	// Java: texture( Assets.Sprites.UNDEAD );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::UNDEAD, 12, 16);

	idle_ = headless::animation(
	    12, true, frames,
	    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3});

	run_ = headless::animation(15, true, frames, {4, 5, 6, 7, 8, 9});

	attack_ = headless::animation(15, false, frames, {14, 15, 16});

	die_ = headless::animation(12, false, frames, {10, 11, 12, 13});

	play(idle_);
}

// Java: @Override public void die() (:47-54)
void UndeadSprite::die() {
	MobSprite::die();
	levels::Level& level = requireLevel("UndeadSprite::die");
	if (ch == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "UndeadSprite::die(): ch is null (Java NPE'd at ch.pos, "
		    "UndeadSprite.java:49)");
	}
	if (flagAt(level.heroFOV, ch->pos, "UndeadSprite::die")) {
		// Java: emitter().burst( Speck.factory( Speck.BONE ), 3 );
		// The emitter pool is absent without a live GameScene, so the burst is
		// guarded (Java would NPE there).
		watabou::noosa::particles::Emitter* const emitter = this->emitter();
		if (emitter != nullptr) {
			emitter->burst(effects::Speck::factory(effects::Speck::BONE), 3);
		}
	}
}

// Java: @Override public int blood() (:56-59)
int UndeadSprite::blood() {
	return 0xFFCCCCCC;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
