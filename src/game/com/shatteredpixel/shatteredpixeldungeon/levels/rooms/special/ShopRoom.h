// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ShopRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/ShopRoom.java (410 lines)
//
// WHAT THIS IS: the shop room. It sizes itself from the number of items it
// stocks, paints a walled shop floor, places the shopkeeper, lays the stock
// out clockwise around the entrance, and generates that stock by depth.
//
// PARTIAL CONTENT
//   Most item classes the Java stock draws on are not ported yet. The port
//   keeps Java's control flow, the depth switch, the two fixed food rations
//   (SmallRation IS ported) and every RNG draw whose surrounding code is
//   representable; each missing item is a TODO naming its exact Java class.
//   Generator-based selections are skipped: Generator is ported, but its
//   tables still name mostly-unported classes and a selection of one aborts
//   (Generator.cpp), so calling it would make a shop unusable. The tier table
//   lookup is kept so the depth-to-tier mapping cannot silently drift. The
//   stock is therefore incomplete until those families land, and
//   spacesNeeded()/minWidth() are correspondingly smaller than Java's.
//
// REPRESENTATION DECISIONS
//   * Java's `itemsToSpawn` is nullable and generated lazily. The port keeps
//     the list plus itemsGenerated_; spacesNeeded()/paint() populate it on
//     first use, exactly like Java's `if (itemsToSpawn == null)`.
//   * minWidth()/minHeight() are const in the ported Room API (Java's are
//     not), so the lazily written fields are mutable. The observable
//     behaviour is Java's; only the constness spelling differs.
//   * Level::drop() is still a loud stub (Item/Heap placement is not
//     finished), so placeItems() follows Java's spiral exactly but aborts at
//     the first actual drop. An empty stock paints fully, which is what the
//     unit test exercises.
//   * Java does not override maxWidth()/maxHeight(); SpecialRoom's 10 is the
//     cap. They are overridden here only to pin that contract explicitly.
//
// UNPORTED DEPENDENCIES (each has a TODO at its Java call site)
//   Shopkeeper, Torch, MissileWeapon (and every missile), TippedDart,
//   Alchemize, Bag/ChooseBag (all four bags), PotionOfHealing, the exotic
//   potion family, ScrollOfIdentify/ScrollOfRemoveCurse/ScrollOfMagicMapping,
//   Bomb, Honeypot, Ankh, StoneOfAugmentation, TimekeepersHourglass (and its
//   sandBag), Artifact and Stylus.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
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

class ShopRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"ShopRoom";

	ShopRoom() = default;
	~ShopRoom() override = default;

	// Java: @Override public int minWidth() (:71-74) / minHeight() (:76-79)
	int minWidth() const override;
	int minHeight() const override;
	// Java inherits SpecialRoom's maxWidth()/maxHeight() (:10); explicit here
	// only to pin the contract.
	int maxWidth() const override;
	int maxHeight() const override;

	// Java: public int spacesNeeded() (:81-98). The brief's "spaceNeeded" is
	// this method. Const in C++ because minWidth()/minHeight() are const; the
	// cached list is mutable, see the header note.
	int spacesNeeded() const;

	// Java: public void paint(Level level) (:100-113)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:115-118): always false -- no wandering or teleporting into shops.
	bool canPlaceCharacter(
		const spd::game::com::watabou::utils::Point& p,
		Level& l) const override;

	// -fno-rtti type test: true for ShopRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected ArrayList<Item> itemsToSpawn; (:69). Java's null means
	// "not generated yet"; itemsGenerated_ carries that state because an
	// ArrayList has no null spelling.
	mutable spd::ArrayList<spd::Ref<items::Item>> itemsToSpawn;
	mutable bool itemsGenerated_ = false;

	// Java: protected void placeShopkeeper(Level level) (:120-128).
	// TODO(Shopkeeper): the NPC mob is not ported; the body is a documented
	// guard (see the .cpp).
	void placeShopkeeper(Level& level);

	// Java: protected void placeItems(Level level) (:130-225)
	void placeItems(Level& level);

	// Java: protected static ArrayList<Item> generateItems() (:227-364).
	// Returns the subset of Java's stock that has a C++ port today; every
	// omitted entry is a TODO in the .cpp.
	static spd::ArrayList<spd::Ref<items::Item>> generateItems();

	// Java: protected static Bag ChooseBag(Belongings pack) (:366-408).
	// TODO(bags): Bag, Backpack and the four bag subclasses are not ported, so
	// there is no C++ method yet; generateItems() documents the null fallback.
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
