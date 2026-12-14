// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   DamageWand.java (77 lines)
//
// PORTED: the min()/max() accessor pair over the abstract min(int)/max(int),
// statsDesc() over the ported Messages text layer, and upgradeStat1().
//
// LOUD STUB: damageRoll(int) (:51-63) -- Hero.heroDamageIntRange and the
// WandEmpower buff are unported (the Sample tail too). damageRoll() keeps
// Java's delegation to it.
//
// This class is abstract in Java (min(int)/max(int) are abstract) and is not
// registered; generated wands derive from it.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

class DamageWand : public Wand {
public:
	const char* javaClassName() const override;

	DamageWand();
	~DamageWand() override = default;

	// Java (:35-37) / (:39) / (:41-43) / (:45).
	int min();
	virtual int min(int32_t lvl) = 0;
	int max();
	virtual int max(int32_t lvl) = 0;
	int damageRoll();
	virtual int damageRoll(int32_t lvl);

	// Java (:65-71).
	spd::String statsDesc() override;

	// Java (:73-76).
	spd::String upgradeStat1(int32_t level) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
