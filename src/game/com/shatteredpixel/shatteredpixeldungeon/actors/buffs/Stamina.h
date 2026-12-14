// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Stamina (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Stamina.java (51 lines): a POSITIVE FlavourBuff with a 100-turn
//   DURATION that reuses BuffIndicator.HASTE and the remaining-time fade.
//
// NOT PORTED: tintIcon(Image&) -- com.watabou.noosa.Image is unported, so
//   Java's icon.hardlight(0.5f, 1f, 0.5f) refuses loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Stamina : public FlavourBuff {
public:
	// Java: public static final float DURATION = 100f; (:29).
	static constexpr float DURATION = 100.0f;

	// Java's instance initializer (:31-33): POSITIVE only.
	Stamina();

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
