// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Senior.java (50 lines)
//
// The tougher monk variant: it drops a Pasty every time and its travelling
// move shortens the Focus cooldown by a further 1.66 on top of Monk's 0.67
// (3.33 total, double the regular monk's 1.67). Everything else -- Focus,
// the parry, the save key -- is inherited from Monk.
//
// spriteClass and loot are the dotted Java names (sprites are unported;
// Pasty has no C++ port, so createLoot() reaches the registry's loud refusal
// for an unknown class, exactly like Spinner's MysteryMeat).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Monk.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Senior : public Monk {
public:
	Senior();

	const char* javaClassName() const override;

	// Java: @Override public void move( int step, boolean travelling )
	// (:37-43)
	void move(int step, bool travelling) override;

	// Java: @Override public int damageRoll() (:45-48)
	int32_t damageRoll() override;

	// Port seam (see Monk::messageClass): Java's Messages.get(this, ...)
	// starts at Senior, then walks to Monk. The chain keeps both.
	const messages::MessageClass* messageClass() const override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
