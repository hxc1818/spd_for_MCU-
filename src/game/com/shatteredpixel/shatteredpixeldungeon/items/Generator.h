// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Generator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Generator.java (974 lines)
//
// WHAT THIS IS: the weighted item tables and the deck bookkeeping behind
// every levelgen item drop. The Java enum constants carry mutable per-run
// state (probs, seed, dropped, ...), so like StandardRoom::SizeCategory each
// constant is a plain object: `Category` is the ordinal-only enum and
// `CategoryInfo` is the Java enum instance's data, reached through
// Generator::info(Category).
//
// REPRESENTATION DECISIONS
//   * Java's `Class<?>[] classes` becomes `const char*[]` of JVM BINARY
//     names (nested classes use '$'). A name is only resolved, through the
//     Bundlable class registry, at the moment an item is actually selected:
//     an unported class therefore aborts there with its exact Java name,
//     never at static-init time and never by being silently skipped.
//   * Java's LinkedHashMap<Category,Float> iteration order is insertion
//     order, and every insert happens in Category.values() order, so the
//     port stores the maps as arrays indexed by ordinal and rebuilds
//     Random.chances() vectors in that order. Same draws, same order.
//   * Java's Long seed (nullable) is `hasSeed` + `seed`.
//   * `classes` may be empty (WEAPON, MISSILE); Java would throw on a lookup
//     into them and the port keeps that as a loud Java-style exception.
//
// TEST SEAM: setSelectionObserverForTest() is called just before the exotic
// mapping and instantiation of a selected item. When it is installed the
// selection returns null instead of constructing an item, so a test can
// replay Java's exact RNG stream even when the selected class is unported.
// It has no effect on the game (default null).
#pragma once

#include <array>
#include <cstdint>
#include <type_traits>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class Generator {
public:
	// Java: public enum Category (:221-611). ORDER IS PART OF THE CONTRACT:
	// it is the iteration order of every category map and the order of the
	// save keys' values() walk.
	enum class Category {
		TRINKET = 0,
		WEAPON = 1,
		WEP_T1 = 2,
		WEP_T2 = 3,
		WEP_T3 = 4,
		WEP_T4 = 5,
		WEP_T5 = 6,
		ARMOR = 7,
		MISSILE = 8,
		MIS_T1 = 9,
		MIS_T2 = 10,
		MIS_T3 = 11,
		MIS_T4 = 12,
		MIS_T5 = 13,
		WAND = 14,
		RING = 15,
		ARTIFACT = 16,
		FOOD = 17,
		POTION = 18,
		SEED = 19,
		SCROLL = 20,
		STONE = 21,
		GOLD = 22,
	};

	// Java: Category.values().length. Not a Java constant (an enum cannot
	// declare it), so it lives beside values().
	static constexpr int CATEGORY_COUNT = 23;

	// Java: Category.values(), declaration order.
	static const std::array<Category, CATEGORY_COUNT>& values();

	// Java ordinal(), used for every array lookup in this port.
	static int ordinal(Category cat);

	// The data half of a Java enum constant (:254-280). `probs` etc. are the
	// mutable deck state the Java enum object carries.
	struct CategoryInfo {
		const char* name = "";
		float firstProb = 0.0f;
		float secondProb = 0.0f;
		// Java: Class<? extends Item> superClass -- the binary name.
		const char* superClassName = "";
		// Java: Class<?>[] classes -- JVM binary names, see the header note.
		std::vector<const char*> classes;
		// Java: float[] probs; (never null in Java, may be empty)
		std::vector<float> probs;
		// Java: float[] defaultProbs = null;
		std::vector<float> defaultProbs;
		std::vector<float> defaultProbs2;
		std::vector<float> defaultProbsTotal;
		bool using2ndProbs = false;
		// Java: Long seed = null;
		bool hasSeed = false;
		int64_t seed = 0;
		int dropped = 0;

		// Java: defaultProbs == null (an empty Java array is not null; no
		// category ever assigns one, so empty is the port's null).
		bool hasDefaultProbs() const { return !defaultProbs.empty(); }
		bool hasDefaultProbs2() const { return !defaultProbs2.empty(); }
	};

	// The Java enum instance's data. The table is built once, on first use
	// (function-local static: no static-init-order fiasco with the registry).
	static CategoryInfo& info(Category cat);

	// ------------------------------------------------------------------
	// Deck management (:625-673)
	// ------------------------------------------------------------------
	static void fullReset();
	static void generalReset();
	static void reset(Category cat);

	// Java: undoDrop(Item) -> undoDrop(item.getClass()).
	static void undoDrop(Item& item);
	// Java: undoDrop(Class). The Java test is cls.isAssignableFrom(cat.superClass);
	// without RTTI the port records the ancestor chain of each Category
	// superclass explicitly (see the .cpp) and aborts only for an unknown
	// superclass, never by guessing a hierarchy.
	static void undoDrop(const spd::Class* cls);

	// ------------------------------------------------------------------
	// Selection (:675-891)
	// ------------------------------------------------------------------
	static spd::Ref<Item> random();
	static spd::Ref<Item> random(Category cat);
	static spd::Ref<Item> randomUsingDefaults();
	static spd::Ref<Item> randomUsingDefaults(Category cat);
	// Java: random(Class<? extends Item>).
	static spd::Ref<Item> random(const spd::Class* itemClass);

	static spd::Ref<Item> randomArmor();
	static spd::Ref<Item> randomArmor(int floorSet);
	static spd::Ref<Item> randomWeapon();
	static spd::Ref<Item> randomWeapon(int floorSet);
	template <typename T,
	          typename std::enable_if<std::is_same<T, int32_t>::value &&
	                                      !std::is_same<int32_t, int>::value,
	                                  int>::type = 0>
	static spd::Ref<Item> randomWeapon(T floorSet) {
		return randomWeapon(static_cast<int>(floorSet));
	}
	static spd::Ref<Item> randomWeapon(bool useDefaults);
	static spd::Ref<Item> randomWeapon(int floorSet, bool useDefaults);
	static spd::Ref<Item> randomMissile();
	static spd::Ref<Item> randomMissile(int floorSet);
	template <typename T,
	          typename std::enable_if<std::is_same<T, int32_t>::value &&
	                                      !std::is_same<int32_t, int>::value,
	                                  int>::type = 0>
	static spd::Ref<Item> randomMissile(T floorSet) {
		return randomMissile(static_cast<int>(floorSet));
	}
	static spd::Ref<Item> randomMissile(bool useDefaults);
	static spd::Ref<Item> randomMissile(int floorSet, bool useDefaults);
	// `selected` (optional, used by random() so the observer seam does not
	// turn a selected-but-not-constructed artifact into a ring fallback):
	// true iff an artifact index was chosen, even when the observer returns
	// null.
	static spd::Ref<Item> randomArtifact(bool* selected = nullptr);
	static bool removeArtifact(const spd::Class* artifact);

	// Java: Category.order(Item) (:300-322). Used by Item.itemComparator.
	static int order(Item& item);

	// Java: Category.weP/misTiers (:789-795, :822-828).
	static const std::array<Category, 5>& wepTiers();
	static const std::array<Category, 5>& misTiers();
	// Java: floorSetTierProbs (:613-619).
	static const std::array<std::array<float, 5>, 5>& floorSetTierProbs();

	// ------------------------------------------------------------------
	// Save format (:893-973)
	// ------------------------------------------------------------------
	static void storeInBundle(spd::Bundle& bundle);
	static void restoreFromBundle(spd::Bundle& bundle);

	// ------------------------------------------------------------------
	// Test seam, see the header note.
	// ------------------------------------------------------------------
	typedef void (*SelectionObserver)(Category cat, const char* javaClassName,
	                                  int index);
	static void setSelectionObserverForTest(SelectionObserver observer);

private:
	// Java: private Category(float firstProb, float secondProb, Class
	// superClass) (:282-286) is the table construction; see generatorTables()
	// in the .cpp.

	// Java: Category.subOrderings (:291-297).
	static const std::vector<const char*>* subOrderingFor(
		const char* superClassName);

	// undoDrop bookkeeping: the registry entry of an item's class, and the
	// Java ancestor chain of a Category superclass (see the .cpp).
	static const spd::Class* itemRegistryClass(const Item& item);
	static std::vector<const char*> superClassChain(
		const char* superClassName);

	// The one place a selected class is resolved. In production it looks the
	// binary name up in the Bundlable registry and aborts loudly when the
	// class is not ported; with a test observer installed it reports the
	// selection and returns null instead of constructing.
	static spd::Ref<Item> instantiateSelected(Category cat,
	                                         const char* javaClassName,
	                                         int index,
	                                         bool checkExotic);

	// Java: ExoticPotion.regToExo / ExoticScroll.regToExo lookups
	// (:730-738, :758-766). Returns the exotic binary name for a key, null
	// otherwise; instantiateSelected consumes the Random.Float() draw and
	// applies ExoticCrystals.consumableExoticChance() exactly like Java.
	static const char* exoticFor(const char* javaClassName);

	static SelectionObserver selectionObserver;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
