// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Transmuting
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Transmuting.java
//
// WHAT THIS IS: the two-icon transmutation animation: the old icon fades in,
// then both cross-fade, then the new icon fades out and scales up.
//
// UNPORTED DEPENDENCIES
//   * None of the animation's own: ItemSprite, TalentIcon and CharSprite are
//     all ported now, so the two Java constructors and both show() methods
//     exist. The Image constructor stays as the shared body the Java
//     constructors assign.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
namespace hero {
enum class Talent : int32_t;
}  // namespace hero
}  // namespace actors
namespace items { class Item; }

namespace effects {

class Transmuting : public watabou::noosa::ui::Component {
public:
	// The two Java constructors' shared body: oldSprite/newSprite are already
	// constructed (ItemSprite/TalentIcon in Java) and get added to the group.
	Transmuting(const spd::Ref<watabou::noosa::Image>& oldSprite,
	            const spd::Ref<watabou::noosa::Image>& newSprite);

	// Java: public Transmuting( Item oldItem, Item newItem ) (:52-63)
	Transmuting(items::Item& oldItem, items::Item& newItem);
	// Java: public Transmuting( Talent oldTalent, Talent newTalent ) (:65-76)
	Transmuting(actors::hero::Talent oldTalent, actors::hero::Talent newTalent);

	// Java: @Override public void update() (:106-152)
	void update() override;

	// Java: public static void show( Char ch, Item oldItem, Item newItem )
	// (:154-162)
	static void show(actors::Char& ch, items::Item& oldItem, items::Item& newItem);
	// Java: public static void show( Char ch, Talent oldTalent, Talent newTalent )
	// (:164-172)
	static void show(actors::Char& ch, actors::hero::Talent oldTalent,
	                 actors::hero::Talent newTalent);

private:
	// Java: private enum Phase { FADE_IN, TRANSMUTING, FADE_OUT } (:33-35)
	enum class Phase { FADE_IN, TRANSMUTING, FADE_OUT };

	// Java: private static final float FADE_IN_TIME = 0.2f;
	//   TRANSMUTING_TIME = 1.4f; FADE_OUT_TIME = 0.4f; (:37-39)
	static constexpr float FADE_IN_TIME = 0.2f;
	static constexpr float TRANSMUTING_TIME = 1.4f;
	static constexpr float FADE_OUT_TIME = 0.4f;
	// Java: private static final float ALPHA = 0.6f; (:41)
	static constexpr float ALPHA = 0.6f;

	// Java: Image oldSprite; Image newSprite; (:43-44)
	spd::Ref<watabou::noosa::Image> oldSprite;
	spd::Ref<watabou::noosa::Image> newSprite;

	// Java: private Char target; (:46)
	actors::Char* target = nullptr;

	// Java: private Phase phase; private float duration; private float passed;
	// (:48-50)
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
