// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   DwarfToken.java (67 lines)
//
// PORTED: the stackable/unique identity (:29-34), isUpgradable() = false and
// isIdentified() = true (:36-44).
//
// UNPORTED DEPENDENCY: both remaining overrides read the Imp quest state --
// doPickUp() (:46-53) checks Imp.Quest.mirrorUsed and desc() (:55-63) checks
// Imp.Quest.isOld(). The Imp and its Quest are not ported, so no state can be
// set in this build: the discard branch cannot be entered (the base pickup
// runs) and desc() is the base description. When Imp lands, these two bodies
// are the update sites.
//
// ASSETS: `image = ItemSpriteSheet.TOKEN` is an unported asset id; image_
// keeps Item's default of 0 (the Gold/Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class DwarfToken : public Item {
public:
	DwarfToken();
	~DwarfToken() override = default;

	// Java (:36-39) / (:41-44).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:46-53).
	// The Imp.Quest.mirrorUsed branch is not representable yet; the base
	// pickup runs (see the header note).
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	using Item::doPickUp;

	// Java: @Override public String desc() (:55-63).
	spd::String desc() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
