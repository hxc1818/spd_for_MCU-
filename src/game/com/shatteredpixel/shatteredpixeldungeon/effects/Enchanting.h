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
//   * ItemSprite is not ported. Java's constructor is `super( item.image(),
//     null )` and reads item.glowing().color; the port constructor takes the
//     icon texture and colour directly (the asset seam), and show() refuses
//     while ItemSprite/CharSprite are missing.
//   * Char.sprite, the back-reference: CharSprite exists, but Char::move()/
//     moveSprite() still refuse a non-null Char.sprite, so update()'s
//     positioning block stays guarded and show() is a no-op headless.
//     TODO(Wave 42 lane A): Char::move()/moveSprite() sprite branches
//     (Char.cpp) -- then show() can add the glow to ch.sprite.parent.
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

	// Java: public static void show( Char ch, Item item ) (:109-118).
	// UNPORTED (ItemSprite and CharSprite); with the headless null sprite it
	// is a no-op, with a real sprite it refuses.
	static void show(actors::Char& ch, items::Item& item);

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
