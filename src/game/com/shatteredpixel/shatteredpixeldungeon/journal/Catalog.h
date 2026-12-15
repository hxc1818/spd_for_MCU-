// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Catalog
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/journal/
//   Catalog.java (406 lines)
//
// PORTED
//   * all 22 categories in declaration order with their full item tables:
//     the Generator category lists are read from the ported Generator (one
//     source of truth), ExoticPotion/ExoticScroll/TippedDart come from their
//     ported tables, and the explicit lists (food, bombs, brews, spells,
//     misc consumables, ...) are the verbatim JVM binary names from
//     Catalog.java's static initialiser;
//   * seen/useCount tracking: isSeen/setSeen, useCount/countUse/countUses
//     with the Integer.MAX_VALUE overflow clamp;
//   * totalItems/totalSeen, the equipment/consumable catalog lists,
//     store/restore with Java's exact keys ("catalog_classes",
//     "catalog_seen", "catalog_uses") and unload.
//
// REPRESENTATION DECISIONS
//   * Java's enum becomes a nested scoped enum Type plus static functions
//     (the HeroClass rule: a C++ enum has no methods). Java's
//     `Catalog.POTIONS` spelling is `Catalog::Type::POTIONS`.
//   * A Java `Class<?>` entry is stored as its JVM binary name (the Generator
//     precedent), resolved through the registry only when a caller needs a
//     Class object. This avoids static-initialisation-order hazards.
//   * seen/useCount are LinkedHashMap<Class,..>; the port keeps
//     spd::HashMap (insertion order) keyed by binary name, because a Class
//     identity is exactly its unique binary name.
#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "compat/Bundle.h"
#include "compat/java_map.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

class Catalog {
public:
	// Java: public enum Catalog (:127-153), declaration order.
	enum class Type : int32_t {
		// EQUIPMENT
		MELEE_WEAPONS,
		ARMOR,
		ENCHANTMENTS,
		GLYPHS,
		THROWN_WEAPONS,
		WANDS,
		RINGS,
		ARTIFACTS,
		TRINKETS,
		MISC_EQUIPMENT,

		// CONSUMABLES
		POTIONS,
		SEEDS,
		SCROLLS,
		STONES,
		FOOD,
		EXOTIC_POTIONS,
		EXOTIC_SCROLLS,
		BOMBS,
		TIPPED_DARTS,
		BREWS_ELIXIRS,
		SPELLS,
		MISC_CONSUMABLES,
	};
	static constexpr int32_t COUNT = 22;

	// Java: values(), declaration order.
	static const std::array<Type, COUNT>& values();
	// Java: name() / valueOf().
	static const char* typeName(Type cat);
	static Type typeValueOf(const char* name);

	// Java: public Collection<Class<?>> items() (:160-162).
	static spd::ArrayList<const spd::Class*> items(Type cat);
	// Java: public String title() (:172-174).
	static spd::String title(Type cat);
	// Java: public int totalItems() (:176-178).
	static int totalItems(Type cat);
	// Java: public int totalSeen() (:180-186).
	static int totalSeen(Type cat);

	// Java: public static ArrayList<Catalog> equipmentCatalogs (:267-279)
	// and consumableCatalogs (:281-295).
	static spd::ArrayList<Type> equipmentCatalogs;
	static spd::ArrayList<Type> consumableCatalogs;

	// Java: isSeen (:297-304), setSeen (:306-314), useCount (:316-323),
	// countUse (:325-327), countUses (:329-339).
	static bool isSeen(const spd::Class* cls);
	static void setSeen(const spd::Class* cls);
	static int useCount(const spd::Class* cls);
	static void countUse(const spd::Class* cls);
	static void countUses(const spd::Class* cls, int uses);

	// Java: store (:345-375) / restore (:377-395) / unload (:397-404).
	static void store(spd::Bundle& bundle);
	static void restore(spd::Bundle& bundle);
	static void unload();

private:
	// Java's per-constant LinkedHashMap<Class,Boolean> seen and
	// LinkedHashMap<Class,Integer> useCount.
	struct Info {
		spd::HashMap<std::string, bool> seen;
		spd::HashMap<std::string, int> useCount;
	};

	// The per-category state, built on first use (see the .cpp).
	static Info& info(Type cat);
};

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
