// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.BadgeBanner
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   BadgeBanner.java
//
// WHAT THIS IS: the animated badge pop-up. A badge is one 16x16 cell of the
// badges atlas; the banner fades/scales in, holds, then fades out, and the
// static `showing` list tracks the live banners. highlight() finds a shiny
// pixel on the badge (cached per badge) and spawns a Speck star at it.
//
// PORT NOTES
//   * ASSET SEAM: Assets is ported, so the badges atlas defaults to
//     Assets.Interfaces.BADGES through Texture::get; setTexture() still
//     overrides it (headless tests inject one).
//   * Badges.Badge IS ported (Badges.h): Java indexes the atlas by
//     `Badge.image`, and the port reads the same integer through
//     Badges::badgeImage(); the one hard-coded highlight entry is seeded from
//     MASTERY_COMBO's image.
//   * Sample.INSTANCE.play( Assets.Sounds.BADGE ) is wired through the ported
//     Sample facade (Assets.Sounds.BADGE).
//   * `showing` holds non-owning pointers: Java's ArrayList pinned the
//     banners, but a C++ kill() removing the last Ref would destroy the object
//     mid-call. The scene's group owns the banner; this list is only a
//     registry (documented at the field).
//   * The Speck star at the end of highlight() is spawned when the image has a
//     parent group (Java would NPE otherwise); its effects sheet is Speck's
//     usual host seam.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/Point.h"

#include <vector>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class BadgeBanner : public watabou::noosa::Image {
public:
	// Java: public static final float DEFAULT_SCALE = 3; (:38)
	static constexpr float DEFAULT_SCALE = 3;
	// Java: public static final int SIZE = 16; (:39)
	static constexpr int SIZE = 16;

	// Java: public static ArrayList<BadgeBanner> showing = new ArrayList<>();
	// (:50) -- non-owning, see the header note.
	inline static std::vector<BadgeBanner*> showing;

	// Host seam: the badges atlas (Java: Assets.Interfaces.BADGES).
	static void setTexture(const spd::Ref<watabou::noosa::Texture>& badges);

	// Java: public void setup( int index ) (:66-82)
	void setup(int badgeIndex);

	// Java: @Override public void update() (:84-128)
	void update() override;

	// Java: @Override public void kill() (:130-134)
	void kill() override;

	// Java: @Override public void destroy() (:136-140)
	void destroy() override;

	// Java: public static void highlight( Image image, int index )
	// (:150-204)
	static void highlight(watabou::noosa::Image& image, int badgeIndex);

	// Java: public static BadgeBanner show( int image ) (:206-210)
	static spd::Ref<BadgeBanner> show(int image);

	// Java: public static boolean isShowingBadges() (:212-214)
	static bool isShowingBadges();

	// Java: public static Image image( int index ) (:216-223)
	static spd::Ref<watabou::noosa::Image> image(int badgeIndex);

private:
	// Java: private BadgeBanner( int index ) (:52-64)
	explicit BadgeBanner(int badgeIndex);

	// Java: private enum State { FADE_IN, STATIC, FADE_OUT } (:33-35)
	enum class State { FADE_IN, STATIC, FADE_OUT };

	// Java: private static final float FADE_IN_TIME = 0.25f;
	//   STATIC_TIME = 1f; FADE_OUT_TIME = 1.75f; (:41-43)
	static constexpr float FADE_IN_TIME = 0.25f;
	static constexpr float STATIC_TIME = 1.0f;
	static constexpr float FADE_OUT_TIME = 1.75f;

	// Java: private State state; (:36)
	State state = State::FADE_IN;

	// Java: private int index; private float time; (:45-46)
	int index = 0;
	float time = 0;

	// Java: private static TextureFilm atlas; (:48)
	inline static spd::Ref<watabou::noosa::TextureFilm> atlas_;
	// Host seam: the injected badges atlas, else Assets.Interfaces.BADGES.
	inline static spd::Ref<watabou::noosa::Texture> assetTexture_;

	// The badges atlas: the injected sheet, else the real asset resolved
	// through the HAL asset loader (null headless).
	static const spd::Ref<watabou::noosa::Texture>& sheet();
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
