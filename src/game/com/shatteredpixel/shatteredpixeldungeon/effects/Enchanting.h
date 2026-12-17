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
// UNPORTED DEPENDENCIES
//   * ItemSprite's glowing colour: Java's constructor is `super( item.image(),
//     null )` and reads item.glowing().color; the port constructor takes the
//     icon texture and colour directly (the asset seam). show() therefore
//     refuses once the Char.sprite half says the glow should appear.
//   * Assets is not ported: the item icon comes from the caller.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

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
	// The Char.sprite half is ported; the ItemSprite asset half is the
	// documented Item::glowing() seam (see the .cpp).
	static void show(actors::Char& ch, items::Item& item);

	// Port-only: Java show()'s sprite half (:112-114) with the icon texture
	// and glowing colour the caller supplies (the constructor's asset seam).
	// show() will delegate here once Item::glowing() is ported.
	static void showGlow(actors::Char& ch,
	                     const spd::Ref<watabou::noosa::Texture>& icon,
	                     int color);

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
