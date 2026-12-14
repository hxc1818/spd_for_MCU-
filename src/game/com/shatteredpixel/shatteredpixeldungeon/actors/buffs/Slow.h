// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Slow (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Slow.java (52 lines): a FlavourBuff that marks its target NEGATIVE,
//   announces itself, carries the 10-turn DURATION every slowing source
//   spends through, and draws BuffIndicator.TIME with the remaining-time
//   fade.
//
// NOT PORTED: tintIcon(Image&) -- com.watabou.noosa.Image is unported, so
//   Java's icon.hardlight(1f, 0.33f, 0.2f) cannot run. The override refuses
//   loudly rather than silently dropping the tint (same policy as fx()).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Slow : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:34).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:29-32): NEGATIVE + announced.
	Slow();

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
