// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Adrenaline (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Adrenaline.java (53 lines): a POSITIVE, announced FlavourBuff with
//   a 10-turn DURATION, BuffIndicator.UPGRADE and the remaining-time fade.
//
// NOT PORTED: tintIcon(Image&) -- com.watabou.noosa.Image is unported, so
//   Java's icon.hardlight(1, 0, 0) refuses loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Adrenaline : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:35).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:29-33): POSITIVE + announced.
	Adrenaline();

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
