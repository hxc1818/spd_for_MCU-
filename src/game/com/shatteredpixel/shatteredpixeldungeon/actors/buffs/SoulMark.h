// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SoulMark (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/SoulMark.java (58 lines): a NEGATIVE, announced FlavourBuff with a
//   10-turn DURATION, BuffIndicator.INVERT_MARK and the remaining-time fade.
//   The Warlock's soul-mark healing reads it in the unported combat family.
//
// PORTED: tintIcon(Image&) calls Visual::hardlight, and fx(boolean) drives
//   CharSprite's State.MARKED queue. The per-state particle effects the
//   sprite would spawn are still unported there (documented no-ops), but the
//   state bookkeeping is Java's.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class SoulMark : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:30).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:32-35): NEGATIVE + announced.
	SoulMark();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	void fx(bool on) override;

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
