// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ImpShopRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/ImpShopRoom.java (161 lines)
//
// WHAT THIS IS: the Imp's shop, a fixed 9x9 ShopRoom whose stock is decided at
// level generation but only placed once the imp shop unlocks. It overrides the
// shop's painting with "generate the stock", tracks whether the shop has
// spawned, and preserves pre-existing heaps by moving them below the room.
//
// UNPORTED DEPENDENCIES (documented, not silent):
//   * ImpShopkeeper and Imp.Quest are unported (registry stubs). The keeper's
//     position is computed exactly like Java, but the mob itself cannot be
//     built; placeShopkeeper() is a documented guard, the same policy
//     ShopRoom::placeShopkeeper() follows. onLevelLoad()'s quest check has no
//     C++ equivalent yet.
//   * GameScene / ShatteredPixelDungeon.scene() are unported (rendering).
//   * Level::drop is a loud stub, so spawnShop()/placeItems() abort after
//     Java's RNG draws.
//
// ENTRANCE DEVIATION: Java overrides `entrance()` to synthesize a Door when
// there is no connection. SpecialRoom::entrance() is NOT virtual in the C++
// port, and overriding a non-virtual base method is forbidden, so the override
// cannot be expressed; the cached SpecialRoom::entrance() is used instead.
// This matters only for an unconnected shop.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class ImpShopRoom : public special::ShopRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"ImpShopRoom";

	ImpShopRoom() = default;
	~ImpShopRoom() override = default;

	// Java: @Override public int minWidth()/minHeight()/maxWidth()/maxHeight()
	// (:46-61) -- forced 9x9 for the 48-item stock.
	int minWidth() const override;
	int minHeight() const override;
	int maxWidth() const override;
	int maxHeight() const override;

	// Java: @Override public int maxConnections(int direction) (:63-66)
	int maxConnections(int direction) const override;

	// Java: @Override public void paint(Level level) (:68-75)
	void paint(Level& level) override;

	// Java: public void spawnShop(Level level) (:104-108)
	void spawnShop(Level& level);

	// Java: public boolean shopSpawned() (:128-130)
	bool shopSpawned() const;

	// Java: @Override public void storeInBundle(Bundle) (:135-138) /
	// restoreFromBundle (:141-147)
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public void onLevelLoad(Level level) (:150-157)
	void onLevelLoad(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected void placeShopkeeper(Level level) (:77-96).
	// ShopRoom's method is NOT virtual in the C++ port, so this HIDES it
	// rather than overriding it (the brief forbids overriding non-virtual
	// methods). spawnShop() calls it through the ImpShopRoom type, which is
	// where Java's dispatch would land too.
	void placeShopkeeper(Level& level);

	// Java: @Override protected void placeItems(Level level) (:110-126).
	// Hides ShopRoom::placeItems for the same reason.
	void placeItems(Level& level);

private:
	// Java: private boolean impSpawned = false; (:44)
	bool impSpawned = false;

	// Java: private static final String IMP = "imp_spawned";
	//        private static final String ITEMS = "items";
	static constexpr const char* IMP = "imp_spawned";
	static constexpr const char* ITEMS = "items";
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
