// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MimicSprite.
// See MimicSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MimicSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Mimic::javaClassName() returns this literal (Mimic.cpp kName).
constexpr const char* kMimicName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";

// Java's `ch instanceof Mimic` + `((Mimic) ch).stealthy()`.
bool isStealthyMimic(Char& ch) {
	if (std::strcmp(ch.javaClassName(), kMimicName) != 0) {
		return false;
	}
	return static_cast<mobs::Mimic*>(&ch)->stealthy();
}

}  // namespace

// Java: public MimicSprite() (:49-80)
MimicSprite::MimicSprite() : MimicSprite(0) {}

// C++ stand-in for Java's constructor calling the virtual texOffset().
MimicSprite::MimicSprite(int texOffset) {
	// Java instance initializer (:36-42):
	// adjust shadow slightly to account for 1 empty bottom pixel (used for
	// border while hiding)
	perspectiveRaise = 5 / 16.0f;  // 5 pixels
	shadowWidth = 1.0f;
	shadowOffset = -0.4f;

	// Java: int c = texOffset(); -- the variant value, see the header.
	const int c = texOffset;

	// Java: texture( Assets.Sprites.MIMIC );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::MIMIC, 16, 16);

	advancedHiding = headless::animation(1, true, frames, {0 + c});

	hiding = headless::animation(1, true, frames,
	                            {1 + c, 1 + c, 1 + c, 1 + c, 1 + c, 2 + c});

	idle_ = headless::animation(5, true, frames, {3 + c, 3 + c, 3 + c, 4 + c, 4 + c});

	run_ = headless::animation(10, true, frames,
	                          {3 + c, 4 + c, 5 + c, 6 + c, 6 + c, 5 + c, 4 + c});

	attack_ = headless::animation(10, false, frames,
	                             {3 + c, 7 + c, 8 + c, 9 + c});

	die_ = headless::animation(5, false, frames, {10 + c, 11 + c, 12 + c});

	play(idle_);
}

// Java: @Override public void linkVisuals(Char ch) (:82-88)
void MimicSprite::linkVisuals(Char& ch) {
	MobSprite::linkVisuals(ch);
	if (ch.alignment == Char::Alignment::NEUTRAL) {
		hideMimic(ch);
	}
}

// Java: public void hideMimic(Char ch) (:90-99)
void MimicSprite::hideMimic(Char& ch) {
	if (isStealthyMimic(ch)) {
		play(advancedHiding);
		visibleOutOfFFOV = true;
	} else {
		play(hiding);
		visibleOutOfFFOV = false;
	}
	hideSleep();
}

// Java: @Override public void play(Animation anim) (:101-107)
void MimicSprite::play(const spd::Ref<Animation>& anim) {
	CharSprite::play(anim);
	if (anim != advancedHiding) {
		visibleOutOfFFOV = false;
	}
}

// Java: @Override public void showSleep() (:109-114)
void MimicSprite::showSleep() {
	if (curAnim == hiding || curAnim == advancedHiding) {
		return;
	}
	CharSprite::showSleep();
}

// Java: protected int texOffset() (:45-47)
int MimicSprite::texOffset() {
	return 0;
}

// Java: public static class Golden (:116-121)
MimicSprite::Golden::Golden() : MimicSprite(16) {}

int MimicSprite::Golden::texOffset() {
	return 16;
}

// Java: public static class Crystal (:123-128)
MimicSprite::Crystal::Crystal() : MimicSprite(32) {}

int MimicSprite::Crystal::texOffset() {
	return 32;
}

// Java: public static class Ebony (:130-157)
MimicSprite::Ebony::Ebony() : MimicSprite(48) {}

int MimicSprite::Ebony::texOffset() {
	return 48;
}

// Java: @Override public void hideMimic(Char ch) (:138-141)
void MimicSprite::Ebony::hideMimic(Char& ch) {
	MimicSprite::hideMimic(ch);
	alpha(0.2f);
}

// Java: @Override public void resetColor() (:143-148)
void MimicSprite::Ebony::resetColor() {
	CharSprite::resetColor();
	if (advancedHiding != nullptr && curAnim == advancedHiding) {
		alpha(0.2f);
	}
}

// Java: @Override public void play(Animation anim) (:150-155)
void MimicSprite::Ebony::play(const spd::Ref<Animation>& anim) {
	if (curAnim == advancedHiding && anim != advancedHiding) {
		alpha(1.0f);
	}
	MimicSprite::play(anim);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
