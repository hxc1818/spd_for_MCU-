// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// TrinketCatalyst (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/TrinketCatalyst.java (265 lines) on the ported Item base.
//
// PORTED:
//   * the instance initializer (:57-61): unique = true (`image =
//     ItemSpriteSheet.TRINKET_CATA` is an unported asset id);
//   * isIdentified() (:63-66) = true and isUpgradable() (:68-71) = false;
//   * hasRolledTrinkets() (:87-89);
//   * the Bundle pair (:93-108) with Java's exact "rolled_trinkets" key: the
//     rolled Trinket list is written only when non-empty and restored through
//     Bundle::getCollection;
//   * the nested RandomTrinket (:146-152), registered under its exact
//     $-qualified JVM name.
//
// SEAMS (each is a dependency this tree does not have yet, never a silently
// changed behaviour):
//   * doPickUp(Hero, int) (:73-83): super.doPickUp is Item's loud stub, and
//     the post-pickup Document.ADVENTURERS_GUIDE / GameScene.flashForDocument
//     pair is unported (no Document class in this tree). The override keeps
//     Java's exact if/else shape around the base call.
//   * the nested Recipe (:110-144) extends items.Recipe, which is not ported,
//     so it cannot be declared. Its Java contract: one catalyst ingredient;
//     cost 6; brew duplicates+collects the catalyst, zeroes the ingredient,
//     opens WndTrinket and saves the game; sampleOutput is a
//     Trinket.PlaceHolder.
//   * the nested WndTrinket (:154-264) and its RewardWindow (:203-262) are
//     the alchemy-picker UI: IconTitle, ItemButton, RenderedTextBlock,
//     RedButton, WndInfoItem, WndSadGhost, ItemSprite, PixelScene text,
//     Sample, Catalog, Badges, Statistics, Generator and Dungeon.saveAll.
//     Most of those are unported, so the window is not ported. Its data side
//     is: rolledTrinkets is saved/restored here exactly as the window left it.
//
// -fno-rtti: the Messages chain is TrinketCatalyst -> Item ->
// java.lang.Object, and RandomTrinket -> Item -> java.lang.Object.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class TrinketCatalyst : public Item {
public:
	// Java (:110-144): public static class Recipe extends items.Recipe.
	class Recipe;

	// Java (:146): public static class RandomTrinket extends Item.
	class RandomTrinket;

	// Java (:154-264): public static class WndTrinket extends Window.
	class WndTrinket;

	TrinketCatalyst();
	~TrinketCatalyst() override = default;

	// Java (:63-66).
	bool isIdentified() override;

	// Java (:68-71).
	bool isUpgradable() override;

	// Java (:73-83). PARTIAL: see the header note.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java (:87-89).
	bool hasRolledTrinkets();

	// Java (:93-108).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:85): private ArrayList<Trinket> rolledTrinkets = new
	// ArrayList<>();
	spd::ArrayList<spd::Ref<Trinket>> rolledTrinkets;
};

// Java (:110-144), out of line.
class TrinketCatalyst::Recipe : public items::Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<items::Item>>& ingredients) override;
	int32_t cost(
		const spd::ArrayList<spd::Ref<items::Item>>& ingredients) override;
	spd::Ref<items::Item> brew(
		const spd::ArrayList<spd::Ref<items::Item>>& ingredients) override;
	spd::Ref<items::Item> sampleOutput(
		const spd::ArrayList<spd::Ref<items::Item>>& ingredients) override;
};

// Java (:146-152), out of line.
class TrinketCatalyst::RandomTrinket : public Item {
public:
	RandomTrinket();
	~RandomTrinket() override = default;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:154-264), out of line.
class TrinketCatalyst::WndTrinket : public ui::Window {
public:
	explicit WndTrinket(spd::Ref<TrinketCatalyst> cata);
	void onBackPressed() override;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
