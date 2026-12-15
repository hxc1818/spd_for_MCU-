// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Blindness (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Blindness.java (52 lines): a NEGATIVE, announced FlavourBuff with a
//   10-turn DURATION, BuffIndicator.BLINDNESS and the remaining-time fade.
//
// detach() calls Dungeon.observe() after the normal detach (:37-40). The port
// keeps that call, with the NPE Java would hit when there is no hero:
//   * no hero (Dungeon.heroChar() == null) -> NullPointerException, exactly
//     where Java dereferences Dungeon.hero (Dungeon.java:898);
//   * a hero exists -> Dungeon::observe() is a loud stub (Hero, Talent,
//     GameScene and the sight family are unported), so it refuses instead of
//     silently skipping the vision update.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Blindness : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:29).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:31-34): NEGATIVE + announced.
	Blindness();

	void detach() override;

	int32_t icon() override;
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
