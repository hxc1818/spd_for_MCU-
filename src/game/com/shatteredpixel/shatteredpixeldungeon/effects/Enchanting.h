// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Enchanting
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Enchanting.java
//
// WHAT THIS IS: the glow that plays over a character while an item is being
// enchanted: fade in, hold (tinting toward the glyph colour), fade out.
//
// ASSET SEAM
//   * Java's constructor is `super( item.image(), null )` and reads
//     item.glowing().color. The port constructor takes the icon texture and
//     colour directly; show() resolves them from ItemSpriteSheet (the items
//     texture and the item's film frame) and refuses loudly while the sheet is
//     not initialized (Assets.Sprites.ITEMS is the missing asset).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors { class Char; }
namespace items { class Item; }

namespace effects {

class Enchanting : public watabou::noosa::Image {
public:
	// Asset seam for Java's Enchanting( Item item ): `icon` is the item's
	// sprite image, `color` the glowing colour (-1 when the item does not
	// glow, exactly Java's item.glowing() == null case).
	Enchanting(const spd::Ref<watabou::noosa::Texture>& icon, int color);

	// Java: @Override public void update() (:65-107)
	void update() override;

	// Java: public static void show( Char ch, Item item ) (:106-115).
	// Fully ported: the item's sheet frame and glowing colour feed the
	// constructor's asset seam. Refuses loudly while ItemSpriteSheet has no
	// items texture (headless before init), and returns early like Java for an
	// invisible target sprite (the port also returns for a null one).
	static void show(actors::Char& ch, items::Item& item);

	// Port-only: Java show()'s sprite half (:112-114), with the caller
	// supplying the constructor's asset seam (icon texture + glowing colour,
	// -1 for none) and, optionally, the film frame to slice the icon with.
	static void showGlow(actors::Char& ch,
	                     const spd::Ref<watabou::noosa::Texture>& icon,
	                     int color,
	                     const watabou::utils::RectF* frame = nullptr);

private:
	// Java: private enum Phase { FADE_IN, STATIC, FADE_OUT } (:33-35)
	enum class Phase { FADE_IN, STATIC, FADE_OUT };

	// Java: private static final float FADE_IN_TIME = 0.2f;
	//   STATIC_TIME = 1.0f; FADE_OUT_TIME = 0.4f; (:37-39)
	static constexpr float FADE_IN_TIME = 0.2f;
	static constexpr float STATIC_TIME = 1.0f;
	static constexpr float FADE_OUT_TIME = 0.4f;
	// Java: private static final float ALPHA = 0.6f; (:41)
	static constexpr float ALPHA = 0.6f;

	// Java: private int color; (:43)
	int color = -1;

	// Java: private Char target; (:45)
	actors::Char* target = nullptr;

	// Java: private Phase phase; private float duration; private float passed;
	// (:47-49)
	Phase phase = Phase::FADE_IN;
	float duration = 0;
	float passed = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
