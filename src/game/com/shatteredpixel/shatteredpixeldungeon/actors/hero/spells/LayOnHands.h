// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. LayOnHands (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/LayOnHands.java (139 lines)
//
// PORTED:
//   * INSTANCE, icon() (:45-48), desc() (:50-53), targetingFlags() = -1
//     (:55-58), canCast()'s talent gate (:60-63);
//   * onTargetSelected() (:65-105): the adjacency check, the target lookup,
//     affectChar(), the hero turn, the Life-Link duplication and
//     onSpellCast();
//   * affectChar() (:107-138): the barrier cap for the hero and the
//     heal/barrier split for an ally.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 55 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff by name. LifeLinkSpell's buff
//     is queried by its Java name.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, Sample/Assets audio, the sprite operate/zap calls and the
//     floating status text.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class Char;

namespace hero {
namespace spells {

// Java: public class LayOnHands extends TargetedClericSpell (:41).
class LayOnHands : public TargetedClericSpell {
public:
	// Java: public static LayOnHands INSTANCE = new LayOnHands(); (:43).
	static LayOnHands& INSTANCE;

	LayOnHands() = default;
	~LayOnHands() override = default;

	// Java (:45-48).
	int32_t icon() override;

	// Java (:50-53).
	spd::String desc() override;

	// Java (:55-58).
	int32_t targetingFlags() override;

	// Java (:60-63).
	bool canCast(Hero& hero) override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:65-105).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;

private:
	// Java (:107-138).
	void affectChar(Hero& hero, Char& ch);
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
