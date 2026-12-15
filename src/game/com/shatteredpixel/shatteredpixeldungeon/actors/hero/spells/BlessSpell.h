// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. BlessSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/BlessSpell.java (136 lines)
//
// PORTED:
//   * INSTANCE, icon() (:48-51), targetingFlags() = -1 (:53-56), canCast()'s
//     talent gate (:58-61);
//   * onTargetSelected() (:63-98): the target/FOV validation, affectChar(),
//     the self-vs-other turn handling and the Life-Link duplication;
//   * affectChar() (:100-129): Bless and Barrier for the hero, Bless plus the
//     heal/barrier split for an ally, and the Priest Illuminated rider;
//   * desc() (:131-134).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 48 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff by name. LifeLinkSpell's buff
//     is likewise queried by its Java name.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, Sample/Assets audio, Flare VFX, hero.sprite calls and the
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

// Java: public class BlessSpell extends TargetedClericSpell (:44).
class BlessSpell : public TargetedClericSpell {
public:
	// Java: public static final BlessSpell INSTANCE (:46).
	static BlessSpell& INSTANCE;

	BlessSpell() = default;
	~BlessSpell() override = default;

	// Java (:48-51).
	int32_t icon() override;

	// Java (:53-56).
	int32_t targetingFlags() override;

	// Java (:58-61).
	bool canCast(Hero& hero) override;

	// Java (:131-134).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:63-98).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;

private:
	// Java (:100-129).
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
