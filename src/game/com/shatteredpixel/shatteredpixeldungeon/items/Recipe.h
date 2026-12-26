// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Recipe
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Recipe.java (271 lines) for the abstract API and the table-driven base:
//
//   * the four abstract methods (:68-74) testIngredients/cost/brew/
//     sampleOutput;
//   * the nested SimpleRecipe (:77-163): getIngredients() through the class
//     registry, the needed-quantities matching in testIngredients()/brew(),
//     cost() and the registry-backed sampleOutput();
//   * usableInRecipe(Item) (:257-268) -- the Wand/MissileWeapon rules are
//     represented by their dotted class names (-fno-rtti);
//   * findRecipes(ArrayList<Item>) (:222-255) -- Java's table-selection
//     algorithm, verbatim.
//
// NOT PORTED (documented, not silently dropped): the four static recipe
// tables (:170-220). Every entry is a nested Recipe class of an item or
// alchemy class (Scroll.ScrollToStone, ExoticPotion.PotionToExotic,
// ArcaneResin.Recipe, BlizzardBrew.Recipe, StewedMeat.oneMeat, ...), and every
// one of those nested classes was skipped by its owner's wave while this base
// did not exist (see Bomb.h, Elixir.h, WildEnergy.h, ...); Trinket and
// TrinketCatalyst are not ported at all. The tables are therefore empty here,
// findRecipes() keeps Java's exact algorithm over them, and it logs once when
// it is asked to match a non-empty ingredient list, so an empty answer is
// never mistaken for "Java found nothing". When a nested Recipe is ported,
// add its object to the matching table below.
//
// SIGNATURE REDUCTIONS (the -fno-rtti / ownership rules):
//   * Java's ArrayList<Item> is spd::ArrayList<spd::Ref<Item>> (Item is
//     Ref-owned, compat.h). The list itself is passed by const reference:
//     no recipe mutates the list structure, only the items it holds.
//   * Java returns Item; the port returns spd::Ref<Item>, the same object
//     identity Java's reference carries (null = Java null).
//   * Class<?extends X> becomes the dotted JVM binary name (spd::String).
//
// Neither Recipe nor SimpleRecipe is Bundlable (Recipe.java declares no such
// interface and the generated registry has no Recipe$ entries), so nothing
// here is registered.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

// Java: public abstract class Recipe (:66).
class Recipe {
public:
	virtual ~Recipe() = default;

	// Java (:68-74). All four take the ingredient list by const reference
	// (see the header note). Java's raw Item elements are Ref<Item> here.
	virtual bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) = 0;
	virtual int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) = 0;
	virtual spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) = 0;
	virtual spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) = 0;

	// Java (:77): public static abstract class SimpleRecipe extends Recipe.
	// Declared inside and defined after Recipe's closing brace: C++ cannot
	// derive a nested class from its still-incomplete enclosing class.
	class SimpleRecipe;

	// Java (:222-255). Returns non-owning pointers into the static tables
	// (Java returned references to the same singleton objects).
	static spd::ArrayList<Recipe*> findRecipes(
		const spd::ArrayList<spd::Ref<Item>>& ingredients);

	// Java (:257-268). Item& because the Java body calls the non-const
	// isUpgradable().
	static bool usableInRecipe(Item& item);

	// Port-only accessors for QuickRecipe's 9-page Alchemy Guide (avoids
	// duplicating the stateless recipe implementations or using RTTI).
	static Recipe* seedToPotionRecipe();
	static Recipe* scrollToStoneRecipe();
	static Recipe* potionToExoticRecipe();
	static Recipe* scrollToExoticRecipe();
	static Recipe* enhanceBombRecipe();
	static const std::vector<const char*>& enhanceBombIngredients();
	static Recipe* liquidMetalRecipe();
	static Recipe* cookFruitRecipe();
	static Recipe* meatPieRecipe();
	static Recipe* unstableBrewRecipe();
	static Recipe* unstableSpellRecipe();
	static Recipe* alchemizeRecipe();
	static SimpleRecipe* findSimpleRecipe(const char* outputClassName,
	                                      int32_t outQty = -1);
};

// Java (:77-163).
class Recipe::SimpleRecipe : public Recipe {
public:
	// Java (:90-98): one fresh instance per input, quantity set.
	spd::ArrayList<spd::Ref<Item>> getIngredients();

	// Java (:100-122).
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

	// Java (:124-126).
	int32_t cost(const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

	// Java (:128-150).
	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

	// Java (:152-162): ingredients are ignored, the output does not vary.
	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

protected:
	// Java (:80-87): the subclass fills these in.
	// Class<?extends Item>[] inputs -> dotted names; each class is unique.
	spd::ArrayList<spd::String> inputs;
	std::vector<int32_t> inQuantity;

	// Java field `cost` collides with the method cost(ArrayList); the field
	// gets the underscore (the Item.h rule).
	int32_t cost_ = 0;

	spd::String output;
	int32_t outQuantity = 1;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
