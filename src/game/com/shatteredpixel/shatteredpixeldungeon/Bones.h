// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Bones
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Bones.java
//   (272 lines)
//
// PORTED
//   * the carried remains state: depth/branch (Java's -1 sentinels), the
//     picked item and hero class;
//   * pickItem(Hero): the inventory/weapon/armor/artifact/misc/ring/quickslot
//     choice, the backpack scan, the stackable quantity halving and the
//     3-item cap, all with Java's RNG call order;
//   * lootAtCurLevel(): the exact-depth rule for branch 0 and the
//     region-match rule for branch 1;
//   * get(): the real FileUtils read of bones.dat (an unreadable file is
//     Java's IOException -> null), the cached-field read of level/branch/item/
//     hero_class, the artifact uniqueness replacement (Generator.removeArtifact
//     + registry newInstance), the Gold fallback, the +3 cap, levelKnown for
//     missiles and reset(), the cleared bundle written back to disk, and
//     building the remains result;
//   * leave(): depth/branch computation (capped at five floors above the
//     deepest floor reached, daily runs clear it), the bundle building and the
//     real FileUtils write (a failed write reports like Java's
//     ShatteredPixelDungeon.reportException).
//
// SEAMS
//   * get(Bundle&) is a port addition kept for tests: it performs the same
//     read/loot steps but writes the cleared bundle into `bonesOut` instead of
//     the bones file.
//   * pickItem's `hero.belongings.secondWep`/trueLevel() subset is ported;
//     an item whose concrete class is unported still aborts through the
//     registry when it is used.
//
// REPRESENTATION: Java's nullable static Item/HeroClass are spd::Ref and
// std::optional. lootAtCurLevel() is private in Java and public here so the
// rule is testable without touching the bones file (documented port addition).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/compat.h"
#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
}  // namespace hero
}  // namespace actors
namespace items {
class Item;
}  // namespace items

class Bones {
public:
	// Java's private keys (:43-48), verbatim -- they are the save format.
	static constexpr const char* BONES_FILE = "bones.dat";
	static constexpr const char* LEVEL = "level";
	static constexpr const char* BRANCH = "branch";
	static constexpr const char* ITEM = "item";
	static constexpr const char* HERO_CLASS = "hero_class";

	// Java: public static void leave() (:56-84). Reads the hero's remains and
	// writes bones.dat through FileUtils.
	static void leave();

	// Java: public static ArrayList<Item> get() (:154-258). Java's null
	// return is an empty optional.
	static std::optional<spd::ArrayList<spd::Ref<items::Item>>> get();

	// PORT ADDITION (test seam): the in-memory half of get() with the cleared
	// bones bundle written to `bonesOut` instead of the bones file. depth/
	// branch are read from the file when still unset, exactly like get().
	static std::optional<spd::ArrayList<spd::Ref<items::Item>>> get(
		spd::Bundle& bonesOut);

	// Java: private static boolean lootAtCurLevel() (:260-271). Public here
	// so the depth/branch rule is testable without FileUtils.
	static bool lootAtCurLevel();

	// Test seam: the private statics have no Java setter, but the rule above
	// cannot be exercised otherwise in a headless build.
	static void setLevelForTest(int depth, int branch);
	static int depthForTest();
	static int branchForTest();

private:
	// Java: private static int depth = -1; / branch = -1; (:50-51)
	static int depth;
	static int branch;

	// Java: private static Item item; / HeroClass heroClass; (:53-54)
	static spd::Ref<items::Item> item;
	static std::optional<actors::hero::HeroClass> heroClass;

	// Java: private static Item pickItem(Hero hero) (:86-152)
	static spd::Ref<items::Item> pickItem(actors::hero::Hero& hero);

	// Java's bones-file read block (:160-178), shared by get() and the Bundle
	// seam. Fills depth/branch/item/heroClass; false is Java's IOException
	// path (the caller returns null).
	static bool loadFromFile();
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
