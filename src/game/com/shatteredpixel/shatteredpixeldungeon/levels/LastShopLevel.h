// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.LastShopLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   LastShopLevel.java (207 lines)
//
// WHAT THIS IS: the small city-themed floor that holds the Imp's shop after the
// Dwarf King (depth 26). The Java class extends RegularLevel -- NOT CityLevel,
// despite reusing the city textures, painter and descriptive text. It builds a
// single line of rooms (entrance, the Imp shop, exit), paints it with the city
// palette, and rewrites secret doors into normal doors.
//
// WHAT IS PORTED
//   * the constructor colours (:48-51);
//   * tilesTex()/waterTex() (:53-61), guarded like every region level;
//   * build()'s CHASM feeling plus the SECRET_DOOR -> DOOR rewrite after the
//     regular pass (:63-78);
//   * initRooms() (:80-89) minus the unported ImpShopRoom (see GUARDED);
//   * builder(): LineBuilder with Java's exact path variance/length and
//     tunnel tables (:91-97);
//   * painter(): CityPainter at 0.10 water/4 and 0.10 grass/3, with NO trap
//     table (:99-104);
//   * createMob()/createMobs()/addRespawner() (:106-117): null / empty / null;
//   * createItems()'s Random.Long() generator push/pop (:119-133, Bones
//     unported);
//   * randomRespawnCell(Char) over roomEntrance's points (:135-152);
//   * tileName()/tileDesc() (:154-191) via the CityLevel message bundle;
//   * the class registration.
//
// C++ SHADOWS, NOT OVERRIDES: createMob() and addRespawner() are non-virtual in
// Level.h, so the Java @Override becomes a shadow (exact when called through a
// LastShopLevel).
//
// GUARDED (unported dependency, documented at the site, never a silent skip)
//   * ImpShopRoom is not ported. initRooms() therefore returns Java's list
//     without it; the Imp shop's stock and keeper cannot exist in this build.
//   * Bones is not ported (createItems keeps the RNG push/pop only).
//   * addVisuals()/addWallVisuals() (:193-205) and CityLevel::addCityVisuals/
//     addCityWallVisuals: VFX are unported and Level has no `visuals` Group.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class LastShopLevel : public RegularLevel {
public:
	// Java: the instance initializer (:48-51) sets color1/color2.
	LastShopLevel();
	~LastShopLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override public String tilesTex() (:53-56) /
	// public String waterTex() (:58-61). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override protected boolean build() (:63-78). Public because the
	// port's Level::build() is public.
	bool build() override;

	// Java: @Override public Mob createMob() (:106-109) -- null.
	// C++ SHADOW of Level::createMob() (non-virtual).
	spd::Ref<actors::mobs::Mob> createMob();

	// Java: public Actor addRespawner() (:115-117) -- null.
	// C++ SHADOW of Level::addRespawner() (non-virtual).
	spd::Ref<actors::Actor> addRespawner();

	// Java: @Override public int randomRespawnCell(Char ch) (:135-152)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public String tileName(int tile) (:154-167) /
	// public String tileDesc(int tile) (:169-191)
	spd::String tileName(int tile) override;
	spd::String tileDesc(int tile) override;

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:80-89).
	// GUARDED: ImpShopRoom is unported and omitted.
	RoomList initRooms() override;

	// Java: @Override protected Builder builder() (:91-97)
	spd::Ref<builders::Builder> builder() override;

	// Java: @Override protected Painter painter() (:99-104)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected void createMobs() (:111-113) -- empty.
	void createMobs() override;

	// Java: @Override protected void createItems() (:119-133).
	// GUARDED: Bones is unported.
	void createItems() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
