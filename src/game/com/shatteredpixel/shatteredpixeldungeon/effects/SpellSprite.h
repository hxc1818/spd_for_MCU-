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
//     available texture, exactly like Java's `if (film == null)`; while the
//     sheet is still missing the lookup is retried on every construction and
//     reset(), so a late asset install upgrades a recycled sprite instead of
//     pinning a null sheet (the UiAtlas late-loading rule).
//   * update() positions the icon over the target's sprite (the Char.sprite
//     back-reference is live since Wave 43).
//   * show() gets its sprite from GameScene::spellSprite() (the scene's
//     spells group, GameScene.cpp), exactly like Java. Without an active
//     scene it is a no-op where Java NPEs.
//   * `all` holds weak references: Java's HashMap pinned the sprites, the C++
//     scene group owns them, and a weak_ptr keeps the map from dangling after
//     the scene (the spells group) is destroyed.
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

private:
	// Java: private enum Phase { FADE_IN, STATIC, FADE_OUT } (:40-42)
	enum class Phase { FADE_IN, STATIC, FADE_OUT };

	// Java: private static final int SIZE = 16; (:38)
	static constexpr int SIZE = 16;

	// Retrying resolution shared by the constructor and reset(): resolves
	// Assets.Effects.SPELL_ICONS through Texture::get while it is missing and
	// builds the film from it. See the LATE LOADING note above.
	void resolveSheet();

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
	inline static std::unordered_map<actors::Char*,
	                                 std::weak_ptr<SpellSprite>>
		all;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
