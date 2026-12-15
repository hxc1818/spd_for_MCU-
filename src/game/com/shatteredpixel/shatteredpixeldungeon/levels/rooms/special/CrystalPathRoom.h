// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalPathRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/CrystalPathRoom.java (318 lines)
//
// WHAT THIS IS: the crystal-path room. Six small chambers are laid out on
// either side of the entrance corridor, two pedestals hold prizes, and six
// potions/scrolls are distributed by rarity into the chambers. It spawns three
// CrystalKeys and opens with a REGULAR door.
//
// PORTED
//   * minWidth()/minHeight() = 7 (:48-50);
//   * paint() (:52-252) in full: both layout arms for all four entrance
//     sides, every centre()/drawInside draw, the pedestals, the reward lists,
//     the duplicate bookkeeping, both rarity sorts, and the six drops;
//   * addRewardItem() (:254-287): the no-duplicates draw loop;
//   * canConnect(Point) (:289-302) and the three canPlace* overrides
//     (:304-317).
//
// REPRESENTATION DECISIONS
//   * ExoticCrystals.consumableExoticChance() is an unported trinket. Its Java
//     body returns 0f when the trinket is not equipped (level -1), and no
//     trinket can be equipped in this build, so the two branches are decided
//     exactly for that state after preserving the Random.Float() draw.
//   * The rarity comparators use Generator::info(cat).classes (JVM binary
//     names) and defaultProbsTotal, the port's form of Java's Class[] tables.
//   * ExoticPotion/ExoticScroll maps are name-based
//     (LinkedHashMap<std::string, std::string>), so the comparators and the
//     undoDrop loop compare names, not Class objects.
//   * canConnect(Point) is a SHADOW: Room::canConnect is non-virtual in the
//     port (the Mob::beckon rule). Direct calls on a CrystalPathRoom behave
//     exactly like Java.
//
// UNPORTED DEPENDENCIES: ExoticCrystals (chance fixed at the no-trinket 0f);
// Level::drop (loud stub); Generator selections that name unported classes.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace levels {
namespace rooms {
namespace special {

class CrystalPathRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"CrystalPathRoom";

	CrystalPathRoom() = default;
	~CrystalPathRoom() override = default;

	// Java: @Override public int minWidth() { return 7; } (:48-49)
	int minWidth() const override;
	// Java: public int minHeight() { return 7; } (:50)
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:52-252)
	void paint(Level& level) override;

	// Java: public void addRewardItem(Generator.Category cat,
	//         ArrayList<Item> items, ArrayList<Item> dupes) (:254-287).
	// NAME DEVIATION: rewardItems/dupeItems -- `items` would shadow the
	// items namespace every Item type lives in.
	void addRewardItem(items::Generator::Category cat,
	                   spd::ArrayList<spd::Ref<items::Item>>& rewardItems,
	                   spd::ArrayList<spd::Ref<items::Item>>& dupeItems);

	// Java: @Override public boolean canConnect(Point p) (:289-302).
	// SHADOW of the non-virtual Room::canConnect (see the header note).
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	// Java: @Override public boolean canPlaceGrass/Water/Trap(Point p)
	// (:304-317) -- all false.
	bool canPlaceGrass(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceWater(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceTrap(
		const spd::game::com::watabou::utils::Point& p) const override;

	// -fno-rtti type test: true for CrystalPathRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
