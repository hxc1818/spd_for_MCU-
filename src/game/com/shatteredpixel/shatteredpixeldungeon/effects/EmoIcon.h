// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.EmoIcon
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   EmoIcon.java
//
// WHAT THIS IS: the little emote bubble over a character (sleep, alert,
// investigate, lost). The icon pulses between 1x and maxSize at timeScale, and
// the four subclasses differ only in their icon, size, speed and pivot.
//
// PORT NOTES
//   * Assets/Icons are not ported: each constructor takes the icon Texture
//     (Java: Icons.get( Icons.SLEEP ) ...).
//   * GameScene.add(this) in the base constructor cannot be reproduced without
//     a Ref to `this`; the CALLER adds the icon to a group (documented, like
//     every other effect in this wave).
//   * sprites.CharSprite is not ported: centre tracking refuses loudly when an
//     owner exists and is skipped headless (owner == nullptr).
//   * `width()`/`height()` are Java's scaled-size methods; the port calls
//     widthScaled()/heightScaled() (Visual.h keeps the fields width/height).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace sprites { class CharSprite; }

namespace effects {

class EmoIcon : public watabou::noosa::Image {
public:
	// Java: public EmoIcon( CharSprite owner ) (:33-40) -- plus the icon seam.
	EmoIcon(sprites::CharSprite* owner,
	        const spd::Ref<watabou::noosa::Texture>& icon);

	// Java: @Override public void update() (:42-68)
	void update() override;

	// Java: public static class Sleep extends EmoIcon (:70-97)
	class Sleep;
	// Java: public static class Alert extends EmoIcon (:99-126)
	class Alert;
	// Java: public static class Investigate extends EmoIcon (:128-157)
	class Investigate;
	// Java: public static class Lost extends EmoIcon (:159-186)
	class Lost;

protected:
	// Java: protected float maxSize = 2; timeScale = 1; (:29-30)
	float maxSize = 2;
	float timeScale = 1;

	// Java: protected boolean growing = true; (:32)
	bool growing = true;

	// Java: protected CharSprite owner; (:34)
	sprites::CharSprite* owner = nullptr;

	// Java: protected PointF centerPoint() (:70-72)
	virtual watabou::utils::PointF centerPoint() const;
};

// The subclasses are defined after EmoIcon so they can derive from the
// complete base (same layout as Java's nested static classes).
class EmoIcon::Sleep : public EmoIcon {
public:
	Sleep(sprites::CharSprite* owner,
	      const spd::Ref<watabou::noosa::Texture>& icon);

protected:
	watabou::utils::PointF centerPoint() const override;
};

class EmoIcon::Alert : public EmoIcon {
public:
	Alert(sprites::CharSprite* owner,
	      const spd::Ref<watabou::noosa::Texture>& icon);

protected:
	watabou::utils::PointF centerPoint() const override;
};

class EmoIcon::Investigate : public EmoIcon {
public:
	Investigate(sprites::CharSprite* owner,
	            const spd::Ref<watabou::noosa::Texture>& icon);

protected:
	watabou::utils::PointF centerPoint() const override;
};

class EmoIcon::Lost : public EmoIcon {
public:
	Lost(sprites::CharSprite* owner,
	     const spd::Ref<watabou::noosa::Texture>& icon);

protected:
	watabou::utils::PointF centerPoint() const override;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
