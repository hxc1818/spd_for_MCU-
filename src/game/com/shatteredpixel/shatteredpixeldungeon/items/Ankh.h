// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Ankh
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Ankh.java (134 lines)
//
// PORTED:
//   * the instance initializer (:41-47): bones = true (an ankh may appear in
//     remains). `image = ItemSpriteSheet.ANKH` is an unported asset id, so
//     image_ keeps Item's default (the Dagger policy);
//   * isUpgradable()/isIdentified() (:51-59);
//   * actions() (:61-68): BLESS is offered while the hero's Waterskin is full
//     and this ankh is not blessed. Belongings::getItem is the ported lookup;
//   * execute(BLESS) (:70-91): blessed flips, the waterskin empties, and the
//     hero spends a turn. GLog (log), Sample (audio), CellEmitter/Speck
//     (particles) and the sprite are unported and skipped with comments;
//   * desc() (:93-99), isBlessed()/bless() (:101-107);
//   * the Bundlable pair (:116-128) with Java's exact "blessed" key;
//   * value() (:130-133).
//
// NOT PORTED: glowing() (:109-114) -- ItemSprite.Glowing belongs to the sprite
// layer, which Item.h does not model at all (the BrokenSeal precedent).
//
// -fno-rtti: the Messages chain is Ankh -> Item -> java.lang.Object and
// javaClassName() is the JVM binary name.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class Ankh : public Item {
public:
	// Java (:39): public static final String AC_BLESS = "BLESS";
	static constexpr const char* AC_BLESS = "BLESS";

	Ankh();
	~Ankh() override = default;

	// Java (:51-54).
	bool isUpgradable() override;

	// Java (:56-59).
	bool isIdentified() override;

	// Java (:61-68). NPEs like Java when hero is null.
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:70-91). PARTIAL: the state changes are real, the visual/audio
	// tail is skipped.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:93-99).
	spd::String desc() override;

	// Java (:101-107).
	bool isBlessed() const;
	void bless();

	// Java (:116-128). The "blessed" key is Java's.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:130-133).
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:49): private boolean blessed = false;
	bool blessed = false;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
