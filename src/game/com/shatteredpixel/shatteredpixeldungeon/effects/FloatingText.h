// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.FloatingText
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   FloatingText.java
//
// WHAT THIS IS: the damage/heal/gold numbers that float up and fade out. It
// also stacks same-key texts (a second hit nudges the first one up), optionally
// shows a small icon next to the text, and classifies hit/miss reasons into
// icon ids.
//
// REPRESENTATION DECISIONS
//   * Java extends RenderedTextBlock, which is not ported. The port extends
//     noosa::ui::Component (the same Component/Group ancestry) and owns one
//     BitmapText child (the port's text helper, see PixelScene.h) plus the
//     optional icon Image. The `words` list of RenderedText lines therefore
//     collapses to that single text child; the per-word y shift becomes the
//     component's own setPos(), whose layout() repositions the child exactly
//     like moving every word would.
//   * width() overrides Component.width() in Java. C++ has no virtual slot
//     (Component::width is a plain method), so FloatingText::width() SHADOWS
//     it -- every call site holds a FloatingText*, so dispatch matches Java.
//   * setHightlighting(false)/zoom() have no BitmapText counterpart; the
//     constructor pins the 9px size and the layout note documents the rest.
//   * The text-icon sheet resolves through Texture::get( Assets.Effects
//     .TEXT_ICONS ) or is pre-injected with setTexture(). show() takes its
//     pooled text from a provider seam (Actor's set* pattern); GameScene
//     installs GameScene::status() as that provider when the scene is created.
//   * `stacks` stores non-owning FloatingText pointers: Java's lists pinned
//     the texts, the scene's group owns them here.
//   * getHitReasonIcon()/getMissReasonIcon(): the sort-then-unwind algorithm
//     is fully ported over the reasons that only need ported Char/ring/armor
//     APIs (hero weapon/armor, MirrorImage/Statue/GhostHero weapons,
//     PrismaticImage/ArmoredStatue/GhostHero armor, ChampionEnemy, Bless,
//     talents, rings, Hex, Daze, paralysis, FerretTuft). The one reason
//     source left out is the Mob surprise check, named in FloatingText.cpp.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/SparseArray.h"

#include <string>
#include <vector>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class FloatingText : public watabou::noosa::ui::Component {
public:
	// Java: private static final float LIFESPAN = 1f;
	//   DISTANCE = DungeonTilemap.SIZE; (:33-34)
	static constexpr float LIFESPAN = 1.0f;
	static const float DISTANCE;

	// Java: public static final int ICON_WIDTH = 7; ICON_HEIGHT = 8; (:36-37)
	static constexpr int ICON_WIDTH = 7;
	static constexpr int ICON_HEIGHT = 8;

	// Java: public static TextureFilm iconFilm =
	//   new TextureFilm( Assets.Effects.TEXT_ICONS, ICON_WIDTH, ICON_HEIGHT );
	// (:38) -- built lazily from the injected sheet.
	static const watabou::noosa::TextureFilm* iconFilm();

	// Java: public static int NO_ICON = -1; (:40)
	inline static int NO_ICON = -1;

	// combat damage icons
	inline static int PHYS_DMG = 0;
	inline static int PHYS_DMG_NO_BLOCK = 1;
	inline static int MAGIC_DMG = 2;
	inline static int PICK_DMG = 3;

	// debuff/dot damage icons
	inline static int HUNGER = 5;
	inline static int BURNING = 6;
	inline static int SHOCKING = 7;
	inline static int FROST = 8;
	inline static int WATER = 9;
	inline static int BLEEDING = 10;
	inline static int TOXIC = 11;
	inline static int CORROSION = 12;
	inline static int POISON = 13;
	inline static int OOZE = 14;
	inline static int DEFERRED = 15;
	inline static int CORRUPTION = 16;
	inline static int AMULET = 17;

	// positive icons
	inline static int HEALING = 18;
	inline static int SHIELDING = 19;
	inline static int EXPERIENCE = 20;
	inline static int STRENGTH = 21;

	// currency icons
	inline static int GOLD = 23;
	inline static int ENERGY = 24;

	// hit reason icons
	inline static int HIT_WEP = 36;
	inline static int HIT_ARM = 37;
	inline static int HIT_BLS = 38;
	inline static int HIT_HEX = 39;
	inline static int HIT_DAZE = 40;
	inline static int HIT_ACC = 41;
	inline static int HIT_EVA = 42;
	inline static int HIT_LIQ = 43;
	inline static int HIT_DANCE = 44;
	inline static int HIT_SUPR = 45;
	inline static int HIT_PRES = 46;
	inline static int HIT_MOMEN = 47;

	// miss reason icons
	inline static int MISS_WEP = 72;
	inline static int MISS_ARM = 73;
	inline static int MISS_BLS = 74;
	inline static int MISS_HEX = 75;
	inline static int MISS_DAZE = 76;
	inline static int MISS_ACC = 77;
	inline static int MISS_EVA = 78;
	inline static int MISS_LIQ = 79;
	inline static int MISS_DEF = 80;
	inline static int MISS_TUFT = 81;
	inline static int MISS_RUN = 82;

	// Host seam: the text-icon sheet (Java: Assets.Effects.TEXT_ICONS).
	static void setTexture(const spd::Ref<watabou::noosa::Texture>& icons);

	// Java: public FloatingText() (:136-139)
	FloatingText();

	// Java: @Override public void update() (:141-166)
	void update() override;

	// Java: @Override protected synchronized void layout() (:168-180)
	void layout() override;

	// Java: @Override public float width() (:182-188)
	float width() const;

	// Java: @Override public void kill() (:190-200)
	void kill() override;

	// Java: @Override public void destroy() (:202-206)
	void destroy() override;

	// Java: public void reset( float x, float y, String text, int color,
	//                         int iconIdx, boolean left ) (:208-239)
	void reset(float x, float y, const std::string& textValue, int color,
	           int iconIdx, bool left);

	// Java: public static void show( float x, float y, String text, int color )
	// (:243-245)
	static void show(float x, float y, const std::string& textValue, int color);
	// Java: public static void show( float x, float y, int key, String text,
	//                                int color ) (:247-249)
	static void show(float x, float y, int key, const std::string& textValue,
	                 int color);
	// Java: public static void show( float x, float y, int key, String text,
	//                                int color, int iconIdx, boolean left )
	// (:251-261)
	static void show(float x, float y, int key, const std::string& textValue,
	                 int color, int iconIdx, bool left);

	// Java: public static int getHitReasonIcon( Char attacker, float accRoll,
	//     Char defender, float defRoll ) (:309-...)
	static int getHitReasonIcon(actors::Char& attacker, float accRoll,
	                            actors::Char& defender, float defRoll);

	// Java: public static int getMissReasonIcon( Char attacker, float accRoll,
	//     Char defender, float defRoll )
	static int getMissReasonIcon(actors::Char& attacker, float accRoll,
	                             actors::Char& defender, float defRoll);

	// Port seam standing in for GameScene.status(): returns a pooled text, or
	// nullptr when no scene is active.
	using FloatingTextProvider = spd::Ref<FloatingText> (*)();
	static void setProvider(FloatingTextProvider provider);

private:
	// Java: private static void push( FloatingText txt, int key ) (:263-305)
	static void push(FloatingText& txt, int key);

	// Java: private Image icon; private boolean iconLeft; (:124-125)
	spd::Ref<watabou::noosa::Image> icon;
	bool iconLeft = false;

	// Java: private float timeLeft; (:127)
	float timeLeft = 0;

	// Java: private int key = -1; (:129)
	int key = -1;

	// Java: private static final SparseArray<ArrayList<FloatingText>> stacks
	// (:131) -- non-owning, see the header note.
	inline static watabou::utils::SparseArray<std::vector<FloatingText*>>
	    stacks;

	// The ported RenderedTextBlock content (see REPRESENTATION DECISIONS).
	spd::Ref<watabou::noosa::BitmapText> text_;

	inline static spd::Ref<watabou::noosa::Texture> assetTexture_;
	inline static spd::Ref<watabou::noosa::TextureFilm> iconFilm_;

	inline static FloatingTextProvider provider_ = nullptr;

	// Applies Java's inherited alpha to the children (Component is not a
	// Visual, so there is no alpha field to set).
	void alpha(float value);
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
