// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Recipe
// (SPN v4.0.3), implementation. Recipe.h owns the port's scope, the
// signature reductions and the unported-table policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

// The -fno-rtti spellings of the classes usableInRecipe() asks about.
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";

// -------------------------------------------------------------------------
// Java's four static tables (:170-220). See Recipe.h: every Java entry's
// nested Recipe class is unported in this tree, so each table is empty.
// Kept as functions with function-local statics so a later wave can add
// entries without a static-initialisation-order worry.
// -------------------------------------------------------------------------

const std::vector<std::unique_ptr<Recipe>>& variableRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table;
	return table;
}

const std::vector<std::unique_ptr<Recipe>>& oneIngredientRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table;
	return table;
}

const std::vector<std::unique_ptr<Recipe>>& twoIngredientRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table;
	return table;
}

const std::vector<std::unique_ptr<Recipe>>& threeIngredientRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table;
	return table;
}

// Java's ArrayList<Recipe> result loop over one table (:226-231, :233-237,
// :240-244, :247-251) factored out; the order is the table order.
void addMatching(const std::vector<std::unique_ptr<Recipe>>& table,
                 const spd::ArrayList<spd::Ref<Item>>& ingredients,
                 spd::ArrayList<Recipe*>& result) {
	for (const std::unique_ptr<Recipe>& recipe : table) {
		if (recipe->testIngredients(ingredients)) {
			result.add(recipe.get());
		}
	}
}

}  // namespace

// Java (:222-255).
spd::ArrayList<Recipe*> Recipe::findRecipes(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	// The tables are empty in this build (Recipe.h). Log once so a caller
	// cannot mistake the empty answer for Java's "no recipe matched".
	if (!ingredients.isEmpty()) {
		static bool warned = false;
		if (!warned) {
			warned = true;
			spd::javaLog(
				"Recipe::findRecipes: the static alchemy tables are not "
				"ported (Recipe.java:170-220); no recipe can match in this "
				"build");
		}
	}

	spd::ArrayList<Recipe*> result;

	addMatching(variableRecipes(), ingredients, result);

	if (ingredients.size() == 1) {
		addMatching(oneIngredientRecipes(), ingredients, result);
	} else if (ingredients.size() == 2) {
		addMatching(twoIngredientRecipes(), ingredients, result);
	} else if (ingredients.size() == 3) {
		addMatching(threeIngredientRecipes(), ingredients, result);
	}

	return result;
}

// Java (:257-268).
bool Recipe::usableInRecipe(Item& item) {
	// only upgradeable thrown weapons and wands allowed among equipment items
	if (item.isInstanceOf(kEquipableItemName)) {
		return item.cursedKnown && !item.cursed &&
		       item.isInstanceOf(kMissileWeaponName) && item.isUpgradable();
	} else if (item.isInstanceOf(kWandName)) {
		return item.cursedKnown && !item.cursed;
	} else {
		// other items can be unidentified, but not cursed
		return !item.cursed;
	}
}

// ---------------------------------------------------------------------------
// SimpleRecipe (:77-163).
// ---------------------------------------------------------------------------

// Java (:90-98). Reflection.newInstance(inputs[i]) is the registry lookup;
// Java's next line NPE'd when it returned null, so the port refuses loudly.
spd::ArrayList<spd::Ref<Item>> Recipe::SimpleRecipe::getIngredients() {
	spd::ArrayList<spd::Ref<Item>> result;
	for (int i = 0; i < inputs.size(); i++) {
		spd::Bundlable* const raw = spd::newInstance(inputs.get(i).c_str());
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Recipe::SimpleRecipe::getIngredients: no C++ class is "
				"registered under the Java name \"%s\" (Java's "
				"Reflection.newInstance returned null and the next line "
				"NPE'd)",
				inputs.get(i).c_str());
		}
		const spd::Ref<Item> ingredient(static_cast<Item*>(raw));
		ingredient->quantity(inQuantity[static_cast<size_t>(i)]);
		result.add(ingredient);
	}
	return result;
}

// Java (:100-122).
bool Recipe::SimpleRecipe::testIngredients(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	std::vector<int32_t> needed = inQuantity;

	for (const spd::Ref<Item>& ingredient : ingredients) {
		if (!ingredient->isIdentified()) return false;
		for (int i = 0; i < inputs.size(); i++) {
			// Java: ingredient.getClass() == inputs[i] -- exact class, no
			// subclass match; the JVM binary name is the class identity.
			if (inputs.get(i).equals(ingredient->javaClassName())) {
				needed[static_cast<size_t>(i)] -= ingredient->quantity();
				break;
			}
		}
	}

	for (const int32_t i : needed) {
		if (i > 0) {
			return false;
		}
	}

	return true;
}

// Java (:124-126).
int32_t Recipe::SimpleRecipe::cost(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	(void)ingredients;
	return cost_;
}

// Java (:128-150).
spd::Ref<Item> Recipe::SimpleRecipe::brew(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	if (!testIngredients(ingredients)) return nullptr;

	std::vector<int32_t> needed = inQuantity;

	for (const spd::Ref<Item>& ingredient : ingredients) {
		for (int i = 0; i < inputs.size(); i++) {
			if (inputs.get(i).equals(ingredient->javaClassName()) &&
			    needed[static_cast<size_t>(i)] > 0) {
				if (needed[static_cast<size_t>(i)] <= ingredient->quantity()) {
					ingredient->quantity(
						ingredient->quantity() -
						needed[static_cast<size_t>(i)]);
					needed[static_cast<size_t>(i)] = 0;
				} else {
					needed[static_cast<size_t>(i)] -= ingredient->quantity();
					ingredient->quantity(0);
				}
			}
		}
	}

	// sample output and real output are identical in this case.
	return sampleOutput(spd::ArrayList<spd::Ref<Item>>());
}

// Java (:152-162). Java catches the reflection failure, reports it and
// returns null; the registry lookup returning null is the same failure.
spd::Ref<Item> Recipe::SimpleRecipe::sampleOutput(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	(void)ingredients;
	spd::Bundlable* const raw = spd::newInstance(output.c_str());
	if (raw == nullptr) {
		spd::javaLog(
			"Recipe::SimpleRecipe::sampleOutput: no C++ class is registered "
			"under the Java name \"%s\" (Java caught the reflection "
			"exception and returned null)",
			output.c_str());
		return nullptr;
	}
	const spd::Ref<Item> result(static_cast<Item*>(raw));
	result->quantity(outQuantity);
	return result;
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
