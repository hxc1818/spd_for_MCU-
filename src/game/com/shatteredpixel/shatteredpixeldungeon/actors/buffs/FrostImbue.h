// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// FrostImbue (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/FrostImbue.java (73 lines): a 50-turn POSITIVE weapon imbue
//   (FlavourBuff, so the duration is the actor clock). proc() chills the
//   enemy for 3 turns; the holder is immune to Frost and Chill and attachTo()
//   strips both.
//
// UNPORTED: proc()'s SnowParticle burst needs a CharSprite -- skipped with
// the headless null sprite, refused loudly with a real one.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class FrostImbue : public FlavourBuff {
public:
	// Java's instance initializer (:31-34): POSITIVE + announced.
	FrostImbue();

	// Java: public static final float DURATION = 50f; (:36).
	static constexpr float DURATION = 50.0f;

	// Java: public void proc(Char enemy) (:38-41).
	void proc(Char& enemy);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	// Java (:63-72): the immunity-clearing attach.
	bool attachTo(Char& target) override;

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
