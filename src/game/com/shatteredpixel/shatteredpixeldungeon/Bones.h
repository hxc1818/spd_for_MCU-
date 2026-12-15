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
//   * the representable part of get(): the daily refusal, the artifact
//     uniqueness replacement (Generator.removeArtifact + registry
//     newInstance), the Gold fallback, the +3 cap, levelKnown for missiles
//     and reset(), and building the remains result;
//   * leave()'s depth/branch computation (capped at five floors above the
//     deepest floor reached, daily runs clear it) and its bundle building.
//
// LOUD STUBS
//   * leave()'s FileUtils write and get()'s FileUtils read: the file I/O
//     layer is unported. get() therefore refuses on a fresh process (depth
//     == -1) and only the already-loaded path is representable.
//   * pickItem's `hero.belongings.secondWep`/trueLevel() subset is ported;
//     an item whose concrete class is unported still aborts through the
//     registry when it is used.
//
// REPRESENTATION: Java's nullable static Item/HeroClass are spd::Ref and
// std::optional. lootAtCurLevel() is private in Java and public here so the
// rule is testable without FileUtils (documented port addition).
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

	// Java: public static void leave() (:56-84). PARTIAL: the bundle is
	// built, the FileUtils write is a loud stub.
	static void leave();

	// Java: public static ArrayList<Item> get() (:154-258). Java's null
	// return is an empty optional.
	static std::optional<spd::ArrayList<spd::Ref<items::Item>>> get();

	// PORT ADDITION (headless seam): the representable part of get() when the
	// bones file has already been read and depth/branch are set. The empty
	// bones bundle Java writes back to disk is written to `bonesOut`
	// instead. get() without arguments refuses at the FileUtils read/write.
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
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
