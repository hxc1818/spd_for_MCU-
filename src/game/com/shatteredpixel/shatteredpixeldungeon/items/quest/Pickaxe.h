// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// Pickaxe (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   Pickaxe.java (147 lines)
//
// PORTED: the tier-2 instance data (:47-57), STRReq(+2) (:59-62), actions()
// (drop/throw removed inside the mining level, with the exact-name
// `instanceof MiningLevel` test) (:64-72), keptThroughLostInventory()
// (:74-78, a SHADOW of Item's non-virtual method), targetingPrompt()
// (:79-82), abilityInfo() (:124-128) and upgradeAbilityStat() (:130-134).
//
// LOUD STUB: duelistAbility() (:84-122). The body needs the Hero sprite's
// attack callback, AttackIndicator, Sample and belongings.abilityWeapon.
// AttackIndicator and the sprite animation are unported UI, so the method
// aborts with a message after the null-target early return Java has.

#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class Pickaxe : public weapon::melee::MeleeWeapon {
public:
	Pickaxe();
	~Pickaxe() override = default;

	// Java (:59-62): tier 3 strength requirement with tier 2 damage stats.
	int STRReq(int32_t lvl) override;

	// Java (:64-72).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:74-78). SHADOW: Item::keptThroughLostInventory() is non-virtual
	// in the C++ base (the frozen-API rule), so calls through Item* miss it.
	bool keptThroughLostInventory() const;

	// Java (:79-82).
	spd::String targetingPrompt() override;

	// Java (:124-128).
	spd::String abilityInfo() override;

	// Java (:130-134).
	spd::String upgradeAbilityStat(int32_t level) override;

protected:
	// Java (:84-122). LOUD STUB -- see the header note.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

public:
	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
