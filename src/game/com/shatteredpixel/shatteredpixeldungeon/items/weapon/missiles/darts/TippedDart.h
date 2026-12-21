// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.TippedDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/TippedDart.java (253 lines), the abstract base of the 12
//   seed-tipped darts.
//
// PORTED:
//   * both instance initialisers' real data (:60-64, :167-169): tier = 2,
//     baseUses = 1f and useRoundingInDurabilityCalc = false;
//   * actions() (:68-74) -- remove TIP, add CLEAN;
//   * lostDarts and merge() (:149-163): merging tipped darts into one stack
//     counts the extra darts so they can be handed back as plain darts;
//   * durabilityPerUse(int) (:171-215) for the no-hero case: the base
//     formula, then round(MAX_DURABILITY/use), the 100-use cap and the
//     +0.001f rounding correction;
//   * value() (:217-221): round(7.5f * quantity);
//   * the types table (:223-237) and getTipped() (:239-241), keyed by the JVM
//     binary names Java's Class keys stand for;
//   * randomTipped() (:243-251) through Generator's ported seed category.
//
// WHAT IS A LOUD STUB (aborts naming the missing classes, never a silent
// no-op):
//   * execute()'s CLEAN branch (:76-123) -- GameScene.show/WndOptions,
//     ItemSprite, Item.collect() and the hero sprite operate call; the
//     Item::detachAll it also names is fully ported, but the branch still
//     aborts.
//   * rangedHit() (:127-147): MissileWeapon::rangedHit is a loud stub in this
//     tree; the tail's Catalog.countUse has no port either (the PinCushion and
//     Level::drop parts after it are named in the header of the .cpp).
//   * durabilityPerUse()'s hero branch (:175-201): the Durable Tips factor is
//     real, but the Lotus scan needs `ch instanceof WandOfRegrowth.Lotus`,
//     and Char has no -fno-rtti instanceof seam. (MissileWeapon's own base
//     already refuses a non-null hero through RingOfSharpshooting, so this
//     branch is unreachable in this build.) The ChargedShot bonus (:206-208)
//     is guarded by the null bow.
//   * the types table can only be exercised end-to-end for Sungrass: every
//     other seed class is still a registry stub, so constructing one aborts
//     with its own Java name before getTipped() is reached.
//
// ASSETS: every concrete subclass's `image = ItemSpriteSheet.*` is an unported
// asset id and keeps Item's default (documented per class).
//
// ABSTRACTNESS: Java declares TippedDart abstract even though it adds no
// abstract member. C++ only makes a class abstract through a pure virtual, and
// there is none to inherit here, so the class is constructible -- the same
// situation MissileWeapon.h documents for itself. It is deliberately NOT
// registered in the save registry, so it can never appear in a save or be
// built by reflection.
#pragma once

#include <cstdint>
#include <utility>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

class TippedDart : public Dart {
public:
	// Java (:60-64, :167-169): both instance initialisers.
	TippedDart();
	~TippedDart() override = default;

	// Java (:68-74).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:76-123). The CLEAN branch is a loud stub.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:150): public static int lostDarts = 0;
	static int lostDarts;

	// Java (:152-163).
	Item& merge(Item& other) override;

	// Java (:171-215).
	float durabilityPerUse(int32_t level) override;

	// Java (:217-221).
	int value() override;

	// Java (:223-237): LinkedHashMap<Class<? extends Plant.Seed>,
	// Class<? extends TippedDart>>. -fno-rtti: a class is its JVM binary
	// name. Insertion order is Java's static-block order.
	//
	// spd::HashMap cannot be keyed on spd::String (there is no
	// std::hash<spd::String> in this tree), so the port keeps the same
	// ordered (seed, dart) entries in an ArrayList; the .cpp's lookup loops
	// reproduce get()/containsKey().
	static spd::ArrayList<std::pair<spd::String, spd::String>> types;

	// Java (:239-241).
	static spd::Ref<TippedDart> getTipped(plants::Plant::Seed& s,
	                                      int quantity);

	// Java (:243-251).
	static spd::Ref<TippedDart> randomTipped(int quantity);

	// -fno-rtti / Messages seams. Abstract in Java, so no javaClassName()
	// and no registry entry -- the 12 concrete subclasses each supply both.
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:127-147).
	void rangedHit(actors::Char* enemy, int32_t cell) override;

private:
	// Java (:66): private static final String AC_CLEAN = "CLEAN";
	static constexpr const char* AC_CLEAN = "CLEAN";

	// Java (:165): private static int targetPos = -1; set by rangedHit() and
	// consumed by durabilityPerUse().
	static int targetPos;
};

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
