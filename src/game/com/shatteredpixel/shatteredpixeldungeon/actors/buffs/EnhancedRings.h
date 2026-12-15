// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// EnhancedRings (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/EnhancedRings.java (68 lines): a POSITIVE FlavourBuff for the Rogue
//   ENHANCED_RINGS talent. Attaching and detaching both refresh the hero's
//   derived stats (updateHT(false)); the icon is BuffIndicator.UPGRADE tinted
//   green, and the fade is talent-scaled.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class EnhancedRings : public FlavourBuff {
public:
	// Java's instance initializer (:33-35): POSITIVE only.
	EnhancedRings();

	// Java: @Override public boolean attachTo(Char target) (:37-44).
	bool attachTo(Char& target) override;

	// Java: @Override public void detach() (:46-50).
	void detach() override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
