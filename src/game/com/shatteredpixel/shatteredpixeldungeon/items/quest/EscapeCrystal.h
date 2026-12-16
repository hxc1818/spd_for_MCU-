// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// EscapeCrystal (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   EscapeCrystal.java (383 lines)
//
// WHAT THIS IS: the Imp's vault-escape crystal. It is a unique item with USE as
// its default action; while the hero is in the vault it scores the run and
// returns the hero's belongings, and the item itself carries the stashed
// belongings Bundle across that trip (STORED_ITEMS).
//
// PORTED
//   * identity (:60-67): unique, defaultAction = AC_USE;
//   * actions() (:69-74): USE only, no drop/throw;
//   * the belongings stash/restore data path (:264-337): storeInBundle /
//     restoreFromBundle over Belongings, QuickSlot placeholders, gold and
//     energy. updateQuickslot() is a UI refresh and is omitted (documented);
//   * isUpgradable()/isIdentified() (:339-347);
//   * the Bundle key names (:86-88, :259-261, :349-355).
//
// LOUD STUB
//   * execute() (:76-257): the vault branch needs the scoring windows plus the
//     WndBag item selector, and the non-vault branch needs WndError; the port
//     aborts naming them instead of guessing. The scoring math itself is
//     portable but it is only consumed by those windows.
//   * leaveVault() (:259-311): needs Hero::live (a loud stub), Item::detachAll
//     (a loud stub), the InterlevelScene transition and the Sprite/Sample
//     layer; it aborts before any of them.
//
// REPRESENTATION: Java's nullable Bundle storedItems is
// std::optional<spd::Bundle>.
#pragma once

#include <optional>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class EscapeCrystal : public Item {
public:
	// Java (:65): public static final String AC_USE = "USE";
	static constexpr const char* AC_USE = "USE";

	// Java (:86-88) / (:259-261) / (:349-355).
	static constexpr const char* BELONGINGS = "belongings";
	static constexpr const char* QUICKSLOTS = "quickslots";
	static constexpr const char* GOLD = "gold";
	static constexpr const char* ENERGY = "energy";
	static constexpr const char* STORED_ITEMS = "stored_items";

	EscapeCrystal();
	~EscapeCrystal() override = default;

	// Java (:69-74).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:76-257). LOUD STUB -- see the header note.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	using Item::execute;

	// Java (:264-286): stash the hero's belongings and compare them away.
	void storeHeroBelongings(actors::hero::Hero& hero);

	// Java (:288-337): restore the stash and optionally preserve one item.
	void restoreHeroBelongings(actors::hero::Hero& hero, spd::Ref<Item> preserve);

	// Java (:339-347).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:349-355).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:358): public Bundle storedItems; -- null in Java.
	std::optional<spd::Bundle> storedItems;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:259-311). LOUD STUB -- see the header note.
	void leaveVault(spd::Ref<Item> preserve, int score);
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
