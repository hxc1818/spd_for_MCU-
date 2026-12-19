// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SkeletonSprite.
// See SkeletonSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SkeletonSprite.h"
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

// Java: public SkeletonSprite() (:30-48)
SkeletonSprite::SkeletonSprite() : SkeletonSprite(0, 15) {}

// C++ stand-in for the constructor reading the virtual texOffset()/texHeight().
SkeletonSprite::SkeletonSprite(int texOffset, int texHeight) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.SKELETON );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SKELETON, 12, texHeight);

	idle_ = headless::animation(
	    12, true, frames,
	    {c + 0, c + 0, c + 0, c + 0, c + 0, c + 0, c + 0, c + 0, c + 0, c + 0,
	     c + 0, c + 0, c + 0, c + 1, c + 2, c + 3});

	run_ = headless::animation(15, true, frames,
	                          {c + 4, c + 5, c + 6, c + 7, c + 8, c + 9});

	attack_ = headless::animation(15, false, frames,
	                             {c + 14, c + 15, c + 16});

	die_ = headless::animation(12, false, frames,
	                          {c + 10, c + 11, c + 12, c + 13});

	play(idle_);
}

// Java: protected int texOffset() (:50-52)
int SkeletonSprite::texOffset() {
	return 0;
}

// Java: protected int texHeight() (:54-56)
int SkeletonSprite::texHeight() {
	return 15;
}

// Java: @Override public void die() (:61-68)
void SkeletonSprite::die() {
	MobSprite::die();
	levels::Level& level = requireLevel("SkeletonSprite::die");
	if (ch == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "SkeletonSprite::die(): ch is null (Java NPE'd at ch.pos, "
		    "SkeletonSprite.java:63)");
	}
	if (flagAt(level.heroFOV, ch->pos, "SkeletonSprite::die")) {
		// Java: emitter().burst( Speck.factory( Speck.BONE ), 6 );
		// The emitter pool is absent without a live GameScene, so the burst is
		// guarded (Java would NPE there).
		watabou::noosa::particles::Emitter* const emitter = this->emitter();
		if (emitter != nullptr) {
			emitter->burst(effects::Speck::factory(effects::Speck::BONE), 6);
		}
	}
}

// Java: @Override public int blood() (:70-73)
int SkeletonSprite::blood() {
	return 0xFFCCCCCC;
}

// Java: public static class Vault extends SkeletonSprite (:75-88)
SkeletonSprite::Vault::Vault() : SkeletonSprite(21, 16) {}

int SkeletonSprite::Vault::texOffset() {
	return 21;
}

int SkeletonSprite::Vault::texHeight() {
	return 16;  // 1px taller due to beard
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
