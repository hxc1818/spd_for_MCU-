// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Waterskin
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Waterskin.java (196 lines)
//
// PORTED: the volume state (MAX_VOLUME = 20, isFull(), empty(), fill()), the
// DRINK default action and the actions() list, the info()/status() text, the
// isUpgradable()/isIdentified() answers and the save pair with Java's exact
// "volume" key.
//
// COLLECTDEW PARAMETER: Dewdrop is not ported yet. Java's collectDew(Dewdrop)
// reads only `dew.quantity`, which is Item's field, so the port takes Item& --
// the same base-class stand-in Hero::shoot uses for the unported
// MissileWeapon. When Dewdrop lands this narrows back to Dewdrop&.
//
// LOUD STUBS in execute(DRINK): the healing itself is Dewdrop.consumeDew,
// which is unported, and the VialOfBlood/SHIELDING_DEW modifiers need
// VialOfBlood and the Barrier buff. The drop arithmetic before them is Java's
// exact expression. GLog, Catalog, Sample and HeroSprite are unported too:
// log-only branches are skipped with a comment, and nothing that changes game
// state is skipped silently.
//
// ASSETS: `image = ItemSpriteSheet.WATERSKIN` is an unported asset id; image_
// keeps its base default (the Dagger policy).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class Waterskin : public Item {
public:
	// Java (:41): private static final int MAX_VOLUME = 20. Private in Java;
	// exposed here like Item's action-time constants so tests can pin it.
	static constexpr int32_t MAX_VOLUME = 20;

	// Java (:43, :45): private in Java, exposed for the same reason.
	static constexpr const char* AC_DRINK = "DRINK";
	static constexpr float TIME_TO_DRINK = 1.0f;

	Waterskin();
	~Waterskin() override = default;

	// Java (:57): private int volume = 0. Private in Java; public here so
	// tests can read the state without a hero or the quickslot UI.
	int32_t volume = 0;

	// Java (:74-80).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:83-136). PARTIAL: the arithmetic is ported, the unported calls
	// refuse loudly -- see the header note.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:139-153).
	spd::String info() override;

	// Java (:155-158).
	void empty();

	// Java (:161-168).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:170-172).
	bool isFull() const;

	// Java (:174-184). Item& stands in for the unported Dewdrop (see above).
	void collectDew(Item& dew);

	// Java (:186-189).
	void fill();

	// Java (:191-194): Messages.format("%d/%d", volume, MAX_VOLUME).
	spd::String status() override;

	// Java (:62-71). The "volume" key is Java's.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
