// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MimicSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/MimicSprite.java (126 lines): the mimic's animation
// set (advanced hiding / hiding / idle / run / attack / die), its shadow tweak
// for the hidden border pixel, its hide-on-neutral behaviour and the four
// texture variants.
//
// PORTED: every animation table, linkVisuals()'s neutral-alignment branch,
// hideMimic()'s stealthy split, play()'s visibleOutOfFFOV reset, showSleep()'s
// hiding guard, and the Golden/Crystal/Ebony subclasses (including Ebony's
// alpha overrides).
// REPRESENTATION: texture( Assets.Sprites.MIMIC ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override. Each variant therefore passes its
//     offset to the protected MimicSprite(int) constructor; texOffset() is
//     kept and overridden as documentation of the same value.
//   * play(Animation), showSleep() and Ebony's resetColor() SHADOW their
//     non-virtual base members; each forwards explicitly.
//   * Mimic::stealthy() is reached through a javaClassName check (the port's
//     -fno-rtti stand-in for Java's instanceof + cast).
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class MimicSprite : public MobSprite {
public:
	// Java: public MimicSprite() (:49-80).
	MimicSprite();

	// Java: @Override public void linkVisuals(Char ch) (:82-88).
	void linkVisuals(Char& ch) override;

	// Java: public void hideMimic(Char ch) (:90-99).
	virtual void hideMimic(Char& ch);

	// Java: @Override public void play(Animation anim) (:101-107).
	void play(const spd::Ref<Animation>& anim);

	// Java: @Override public void showSleep() (:109-114).
	void showSleep();

protected:
	// C++ stand-in for Java's virtual texOffset() call from the constructor.
	explicit MimicSprite(int texOffset);

	// Java: protected int texOffset() (:45-47).
	virtual int texOffset();

	// Java (:36-42).
	spd::Ref<Animation> advancedHiding;
	spd::Ref<Animation> hiding;

public:
	// Java: public static class Golden (:116-121), Crystal (:123-128),
	// Ebony (:130-157). Declared here and defined after the class because a
	// nested class cannot derive from its still-incomplete enclosing class.
	class Golden;
	class Crystal;
	class Ebony;
};

// Java: public static class Golden (:116-121).
class MimicSprite::Golden : public MimicSprite {
public:
	Golden();

protected:
	int texOffset() override;
};

// Java: public static class Crystal (:123-128).
class MimicSprite::Crystal : public MimicSprite {
public:
	Crystal();

protected:
	int texOffset() override;
};

// Java: public static class Ebony (:130-157).
class MimicSprite::Ebony : public MimicSprite {
public:
	Ebony();

	void hideMimic(Char& ch) override;

	// SHADOW: CharSprite::resetColor is non-virtual in this port.
	void resetColor();

	void play(const spd::Ref<Animation>& anim);

protected:
	int texOffset() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
