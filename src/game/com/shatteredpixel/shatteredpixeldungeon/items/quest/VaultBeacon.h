// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// VaultBeacon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   VaultBeacon.java (57 lines)
//
// PORTED: the stackable/unique identity (:36-40), onCast() (:42-49) over the
// ported ScrollOfTeleportation::teleportToLocation(), Dungeon::level->entrance(),
// Hero::spendAndNext, Catalog::countUse and Item::detach.
//
// NOT PORTED: glowing() (:51-58) -- Item::glowing() does not exist in the C++
// base yet (the return type belongs to the sprite layer), so there is nothing
// to override. The WHITE colour constant is UI data, not gameplay.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class VaultBeacon : public spells::Spell {
public:
	VaultBeacon();
	~VaultBeacon() override = default;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:42-49).
	void onCast(actors::hero::Hero& hero) override;
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
