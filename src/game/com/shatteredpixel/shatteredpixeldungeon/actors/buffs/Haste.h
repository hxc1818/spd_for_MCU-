// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Haste (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Haste.java (51 lines): a POSITIVE FlavourBuff with a 20-turn
//   DURATION, BuffIndicator.HASTE and the remaining-time fade.
//
// NOT PORTED: tintIcon(Image&) -- com.watabou.noosa.Image is unported, so
//   Java's icon.hardlight(1f, 0.8f, 0f) cannot run; the override refuses
//   loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Haste : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:33).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:29-31): POSITIVE only.
	Haste();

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
