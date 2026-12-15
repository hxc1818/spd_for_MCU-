// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// SummonElemental (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   SummonElemental.java (209 lines):
//
//   * AC_IMBUE (:37), the instance initializer (:39-44), actions() (:46-51)
//     and execute()'s IMBUE branch (:53-61);
//   * onCast() (:63-113): the spawn-point scan and the "re-summon an existing
//     invisible ally" branch are Java's. A fresh elemental is built through
//     the registry and joined to the scheduler with Actor::add (GameScene has
//     no add() in this build; the scene's sprite add is rendering only), then
//     InvisAlly is attached, HP restored and it is teleported in.
//   * desc() (:115-145), the save hooks (:147-170) and the imbue selector's
//     logic (:172-207).
//
// NOT PORTED: ItemSprite.Glowing (Item has no glowing in this port), Sample
// audio, sprite emitters/operate, image ids, Catalog and the nested Recipe
// (Recipe is unported).
//
// NESTED CLASS: InvisAlly is declared inside SummonElemental and defined after
// it (C++ cannot derive a nested class from its still-incomplete enclosing
// class), with its own registry entry under the '$' binary name.
//
// BUNDLE: "summon_class" -- a Java Class, stored through Bundle::putClass so
// the JSON keeps Java's "class <name>" spelling.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class SummonElemental : public Spell {
public:
	// Java (:37): public static final String AC_IMBUE = "IMBUE";
	static constexpr const char* AC_IMBUE = "IMBUE";

	// Java's instance initializer (:39-44).
	SummonElemental();
	~SummonElemental() override = default;

	// Java (:46-51).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:53-61).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	using Item::execute;

	// Java (:63-113).
	void onCast(actors::hero::Hero& hero) override;

	// Java (:115-145).
	spd::String desc() override;

	// Java (:147-152) / (:154-170).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:172-174): the selector's textPrompt().
	spd::String textPrompt();
	// Java (:176-181): the selector's itemSelectable(Item).
	bool itemSelectable(Item& item);
	// Java (:183-207): the selector's onSelect(Item).
	void onSelect(Item* item);

	// The current summon class (Java's private field summonClass), as its JVM
	// binary name.
	const char* summonClassName() const;

	// Test seam: replaces GameScene.selectItem(selector).
	typedef void (*SelectItemHook)(SummonElemental&);
	static void setSelectItemHookForTest(SelectItemHook hook);

	// Java (:209-...): public static class InvisAlly extends AllyBuff.
	class InvisAlly;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: private Class<? extends Elemental> summonClass;
	// -fno-rtti: its JVM binary name.
	const char* summonClass_ = nullptr;

	// Java: GameScene.selectItem(selector). The hook replaces the UI.
	void selectItem();
};

// Java (:209-...). Out of line: a nested class cannot derive from its own
// enclosing class while that class is still being defined. InvisAlly derives
// from AllyBuff, but the same rule applies to the enclosing-class scope.
class SummonElemental::InvisAlly : public actors::buffs::AllyBuff {
public:
	// Java (:211-216): add/remove CharSprite.State.HEARTS.
	void fx(bool on) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
