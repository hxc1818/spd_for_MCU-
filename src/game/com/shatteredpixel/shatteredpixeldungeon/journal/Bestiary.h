// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Bestiary
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/journal/
//   Bestiary.java (418 lines)
//
// PORTED
//   * the nine categories in declaration order, and each category's full
//     entity table (Java's static initialiser) -- enemies, bosses, NPCs,
//     allies, traps and plants, in Java's insertion order;
//   * the class-conversion table (CorpseDust.DustWraith -> Wraith,
//     TenguDartTrap -> PoisonDartTrap, VaultGhoul -> Ghoul, ...);
//   * isSeen/setSeen, encounterCount/countEncounter/countEncounters with the
//     skipCountingEncounters flag and the Integer.MAX_VALUE overflow clamp;
//   * totalEntities/totalSeen, store/restore with Java's exact keys
//     ("bestiary_classes", "bestiary_seen", "bestiary_encounters") and
//     unload.
//
// REPRESENTATION DECISIONS
//   * Java's enum becomes a scoped enum Type plus `Bestiary::REGIONAL`-style
//     aliases and static functions (the HeroClass rule: a C++ enum has no
//     methods). values() is the declaration-order array.
//   * A Java `Class<?>` entry is stored as its JVM binary name (the Generator
//     precedent): a name is resolved through the Bundlable registry only
//     when a caller actually needs a Class object. This keeps the table
//     independent of static-initialisation order across translation units.
//   * seen/encounterCount are LinkedHashMap<Class,..>; the port keeps
//     spd::HashMap (insertion order) keyed by the binary name, because a
//     Class identity is exactly its unique binary name.
//
// LOUD STUB / SKIPPED
//   * title() is ported (Messages only). The icon/UI methods do not exist in
//     this headless class, and there is no UI method in Bestiary.java.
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

class Bestiary {
public:
	// Java: public enum Bestiary (:174-184), declaration order.
	enum class Type : int32_t {
		REGIONAL,
		BOSSES,
		UNIVERSAL,
		RARE,
		QUEST,
		NEUTRAL,
		ALLY,
		TRAP,
		PLANT,
	};
	static constexpr int32_t COUNT = 9;

	// Java spelling `Bestiary.REGIONAL` (the enum constants of Type).
	static constexpr Type REGIONAL = Type::REGIONAL;
	static constexpr Type BOSSES = Type::BOSSES;
	static constexpr Type UNIVERSAL = Type::UNIVERSAL;
	static constexpr Type RARE = Type::RARE;
	static constexpr Type QUEST = Type::QUEST;
	static constexpr Type NEUTRAL = Type::NEUTRAL;
	static constexpr Type ALLY = Type::ALLY;
	static constexpr Type TRAP = Type::TRAP;
	static constexpr Type PLANT = Type::PLANT;

	// Java: values(), declaration order.
	static const std::array<Type, COUNT>& values();
	// Java: name() / valueOf().
	static const char* typeName(Type cat);
	static Type typeValueOf(const char* name);

	// Java: public Collection<Class<?>> entities() (:199-201).
	static spd::ArrayList<const spd::Class*> entities(Type cat);
	// Java: public String title() (:203-205).
	static spd::String title(Type cat);
	// Java: public int totalEntities() (:207-209).
	static int totalEntities(Type cat);
	// Java: public int totalSeen() (:211-217).
	static int totalSeen(Type cat);

	// Java: public static boolean isSeen(Class<?>) (:296-303).
	static bool isSeen(const spd::Class* cls);
	// Java: public static void setSeen(Class<?>) (:305-316).
	static void setSeen(const spd::Class* cls);
	// Java: public static int encounterCount(Class<?>) (:318-325).
	static int encounterCount(const spd::Class* cls);
	// Java: public static boolean skipCountingEncounters (:328).
	static bool skipCountingEncounters;
	// Java: countEncounter (:330-332) / countEncounters (:334-350).
	static void countEncounter(const spd::Class* cls);
	static void countEncounters(const spd::Class* cls, int encounters);

	// Java: store (:356-386) / restore (:388-407) / unload (:409-416).
	static void store(spd::Bundle& bundle);
	static void restore(spd::Bundle& bundle);
	static void unload();

private:
	// Java's per-constant LinkedHashMap<Class,Boolean> seen and
	// LinkedHashMap<Class,Integer> encounterCount. Keys are the JVM binary
	// names as std::string (std::hash<std::string> is the supported key type
	// of spd::HashMap; see compat/java_map.h).
	struct Info {
		spd::HashMap<std::string, bool> seen;
		spd::HashMap<std::string, int> encounterCount;
	};

	// The per-category state, built on first use (see the .cpp).
	static Info& info(Type cat);

	// Java: private static final HashMap<Class<?>, Class<?>> classConversions
	// (:271-294), keyed by binary name.
	static const spd::HashMap<std::string, std::string>& classConversions();
	// Java: classConversions.containsKey/get.
	static const char* convert(const char* className);
};

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
