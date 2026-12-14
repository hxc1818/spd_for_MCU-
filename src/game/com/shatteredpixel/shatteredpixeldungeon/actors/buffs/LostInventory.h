// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// LostInventory (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/LostInventory.java (60 lines): a NEGATIVE marker that tells the
//   hero's Belongings to hide every slot (and refuse to pick items up) until
//   the inventory is found again. Attach sets the flag, detach clears it.
//
// `target instanceof Hero` is the -fno-rtti class-name check; Hero's
// belongings is a value member in the port (Belongings.h), so Java's null
// test is always false and is documented rather than invented.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class LostInventory : public Buff {
public:
	// Java's instance initializer (:30-32): NEGATIVE only.
	LostInventory();

	bool attachTo(Char& target) override;
	void detach() override;

	int32_t icon() override;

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
