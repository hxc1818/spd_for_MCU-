// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.SpellSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   SpellSprite.java
//
// WHAT THIS IS: the little spell icon (food, map, charge, ...) that floats over
// a character, fading in, holding, then fading out. One sprite per character is
// tracked in `all`, so showing a new one kills the old.
//
// PORT NOTES
//   * The spell-icon sheet is Assets.Effects.SPELL_ICONS, resolved through
//     Texture::get (BitmapCache HAL loader); setTexture() still injects one
//     explicitly (tests). The static TextureFilm is built once from the first
//     texture, exactly like Java's `if (film == null)`.
//   * Char.sprite, the back-reference: CharSprite exists, but Char::move()/
//     moveSprite() still refuse a non-null Char.sprite, so update()'s
//     sprite-tracking block stays guarded and show() is a no-op headless
//     (Java skips it for a null sprite too).
//     TODO(Wave 42 lane A): Char::move()/moveSprite() sprite branches
//     (Char.cpp) -- then show() can add the icon to ch.sprite.parent.
//   * GameScene.spellSprite() is not ported, so show() gets its sprite from a
//     provider seam (Actor's set* pattern). Without a provider show() is a
//     no-op, like Java when the scene has no spell sprite.
//   * `all` holds non-owning pointers: Java's HashMap pinned the sprites, the
//     C++ scene group owns them (same decision as TargetedCell::cells).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"

#include <unordered_map>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class SpellSprite : public watabou::noosa::Image {
public:
	// Java (:29-36): public static final int FOOD = 0; MAP = 1; CHARGE = 2;
	//   BERSERK = 3; ANKH = 4; HASTE = 5; VISION = 6; PURITY = 7;
	static constexpr int FOOD = 0;
	static constexpr int MAP = 1;
	static constexpr int CHARGE = 2;
	static constexpr int BERSERK = 3;
	static constexpr int ANKH = 4;
	static constexpr int HASTE = 5;
	static constexpr int VISION = 6;
	static constexpr int PURITY = 7;

	// Host seam: the spell-icon sheet (Java: Assets.Effects.SPELL_ICONS).
	static void setTexture(const spd::Ref<watabou::noosa::Texture>& icons);

	// Java: public SpellSprite() (:56-63)
	SpellSprite();

	// Java: public void reset( int index ) (:65-73)
	void reset(int index);

	// Java: @Override public void update() (:75-113)
	void update() override;

	// Java: @Override public void kill() (:115-119)
	void kill() override;

	// Java: public static void show( Char ch, int index ) (:121-123)
	static void show(actors::Char& ch, int index);
	// Java: public static void show( Char ch, int index, float r, float g,
	//                                float b ) (:125-145)
	static void show(actors::Char& ch, int index, float r, float g, float b);

	// Port seam standing in for GameScene.spellSprite(): returns a fresh or
	// recycled sprite, or nullptr when there is no scene.
	using SpellSpriteProvider = spd::Ref<SpellSprite> (*)();
	static void setProvider(SpellSpriteProvider provider);

private:
	// Java: private enum Phase { FADE_IN, STATIC, FADE_OUT } (:40-42)
	enum class Phase { FADE_IN, STATIC, FADE_OUT };

	// Java: private static final int SIZE = 16; (:38)
	static constexpr int SIZE = 16;

	// Java: private static final float FADE_IN_TIME = 0.2f;
	//   STATIC_TIME = 0.8f; FADE_OUT_TIME = 0.4f; (:44-46)
	static constexpr float FADE_IN_TIME = 0.2f;
	static constexpr float STATIC_TIME = 0.8f;
	static constexpr float FADE_OUT_TIME = 0.4f;

	// Java: private static TextureFilm film; (:48)
	inline static spd::Ref<watabou::noosa::TextureFilm> film_;
	inline static spd::Ref<watabou::noosa::Texture> assetTexture_;

	// Java: private Char target; (:50)
	actors::Char* target = nullptr;

	// Java: private Phase phase; private float duration; private float passed;
	// (:52-54)
	Phase phase = Phase::FADE_IN;
	float duration = 0;
	float passed = 0;

	// Java: private static HashMap<Char, SpellSprite> all = new HashMap<>();
	// (:56) -- non-owning, see the header note.
	inline static std::unordered_map<actors::Char*, SpellSprite*> all;

	inline static SpellSpriteProvider provider_ = nullptr;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
