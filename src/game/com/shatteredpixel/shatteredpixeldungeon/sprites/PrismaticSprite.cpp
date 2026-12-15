// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.PrismaticSprite.
// See PrismaticSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PrismaticSprite.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/PrismaticImage.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// PrismaticImage::javaClassName() returns this literal (PrismaticImage.cpp
// kName).
constexpr const char* kPrismaticImageName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage";

// Java: (PrismaticImage)ch -- null NPEs, a non-image throws
// ClassCastException.
mobs::npcs::PrismaticImage* asPrismaticImage(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	if (std::strcmp(ch->javaClassName(), kPrismaticImageName) != 0) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a PrismaticImage (Java's cast would throw)",
		    where, ch->javaClassName());
	}
	return static_cast<mobs::npcs::PrismaticImage*>(ch);
}

// Java: interval = (Game.timeTotal % 9) / 3f; then the three channels.
void tintFromTimeTotal(PrismaticSprite& sprite) {
	const float interval =
	    std::fmod(watabou::noosa::Game::timeTotal, 9.0f) / 3.0f;
	sprite.tint(
	    interval > 2 ? interval - 2 : std::max(0.0f, 1 - interval),
	    interval > 1 ? std::max(0.0f, 2 - interval) : interval,
	    interval > 2 ? std::max(0.0f, 3 - interval) : interval - 1, 0.5f);
}

}  // namespace

// Java: public PrismaticSprite() (:29-36)
PrismaticSprite::PrismaticSprite() : MirrorSprite() {
	tintFromTimeTotal(*this);
}

// Java: @Override public void updateArmor() (:38-41)
void PrismaticSprite::updateArmor() {
	// Java: updateArmor( ((PrismaticImage)ch).armTier );
	updateArmor(
	    asPrismaticImage(ch, "PrismaticSprite::updateArmor")->armTier);
}

// Java: @Override public void update() (:43-53)
void PrismaticSprite::update() {
	MobSprite::update();

	if (flashTime <= 0) {
		tintFromTimeTotal(*this);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
