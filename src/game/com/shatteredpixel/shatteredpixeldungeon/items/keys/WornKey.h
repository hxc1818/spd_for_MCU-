// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/keys/
//   WornKey.java (61 lines)
//
// PORTED: both constructors (:35-42) -- the no-arg one delegates with depth 0
// -- and the doPickUp() override (:44-58), which delegates to Key::doPickUp.
//
// SKIPPED, UNAVOIDABLY: the support-prompt block at the head of doPickUp
// (:45-55). It is gated on SPDSettings.supportNagged() (unported), saves the
// game (Dungeon::saveAll is a loud stub here) and then opens WndSupportPrompt
// on the render thread (UI). None of those classes is ported, so the block
// cannot be evaluated or run; the pickup itself still runs Key's body.
//
// BUNDLE: WornKey adds NO save fields of its own in Java -- the depth is
// Key's "depth" key (Key.java:71-87) and nothing else is stored. No
// "cause"/extra key exists in this Java version, so none is invented here.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace keys {

class WornKey : public Key {
public:
	WornKey();
	explicit WornKey(int32_t depth);
	~WornKey() override = default;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:44-58).
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	using Key::doPickUp;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
