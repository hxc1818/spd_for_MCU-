// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   HallsLevel.java (280 lines)
//
// WHAT THIS IS: the fifth-region level (Demon Halls). Like the other region
// levels it is RegularLevel with the region's palette, room counts, painter
// settings and descriptive text. It also narrows the view distance with depth
// and carries the region's extra spawn items and DemonSpawner room.
//
// WHAT IS PORTED
//   * the constructor (:64-70): viewDistance = min(26 - Dungeon.depth,
//     viewDistance) followed by color1/color2;
//   * standardRooms()/specialRooms() with Java's exact Random.chances draws
//     (:96-108);
//   * painter(): HallsPainter configured for the WATER/GRASS feeling, exactly
//     the Java call chain (:110-116);
//   * tileName()/tileDesc() via the class's message bundle entries
//     (:151-187).
//
// FEELING / MOBS / PLANTS / NMobs: the Java class does NOT override feel(),
// nMobs(), createMobs(), createItems() or any plant hook -- the only feeling
// dependency is painter()'s setWater/setGrass choice, which is ported. So
// there is nothing extra to port for them here; the base RegularLevel passes
// stay in charge.
//
// GUARDED (unported dependency, no silent skip)
//   * playLevelMusic() (:78-85): Music/Assets (HALLS_TRACK_LIST/
//     HALLS_TRACK_CHANCES, HALLS_TENSE) and Statistics.amuletObtained are not
//     ported; documented no-op exactly like the other region levels (Level's
//     is a no-op).
//   * initRooms() (:87-94): DemonSpawnerRoom is not ported; the base room list
//     is returned unchanged.
//   * create() (:118-123): the two `addItemToSpawn(new Torch())` calls are not
//     representable because Torch is not ported; Level::create() (Java's
//     super.create()) still runs.
//   * trapClasses()/trapChances() (:135-149): the Trap subclasses are not
//     ported, so both return empty. painter() then calls setTraps(...), which
//     RegularPainter accepts without placing anything.
//   * tilesTex()/waterTex() (:125-133): Assets is not ported; both return
//     nullptr, the base class's safe value.
//
// NOT PORTED: addVisuals() (:189-194), addHallsVisuals() (:196-202), Stream
// (:204-248) and FireParticle (:250-279) -- VFX need the noosa emitter/
// particle layer (Group, PixelParticle, Blending, DungeonTilemap) and Level
// has no `visuals` Group yet (Level.h lists it as unported).
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class HallsLevel : public RegularLevel {
public:
	// Java: the instance initializer (:64-70) narrows viewDistance by depth
	// and sets color1/color2.
	HallsLevel();
	~HallsLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:78-85). GUARDED.
	void playLevelMusic() override;

	// Java: @Override public void create() (:118-123). GUARDED: the two
	// Torch spawn items are unported.
	void create() override;

	// Java: @Override public String tilesTex() (:125-128) /
	// public String waterTex() (:130-133). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public String tileName(int tile) (:151-169)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:171-187)
	spd::String tileDesc(int tile) override;

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:87-94)
	RoomList initRooms() override;

	// Java: @Override protected int standardRooms(boolean forceMax) (:96-101)
	int standardRooms(bool forceMax) override;
	// Java: @Override protected int specialRooms(boolean forceMax) (:103-108)
	int specialRooms(bool forceMax) override;

	// Java: @Override protected Painter painter() (:110-116)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected Class<?>[] trapClasses() (:135-141).
	// GUARDED: the Trap subclasses are unported -> empty.
	std::vector<const spd::Class*> trapClasses() override;
	// Java: @Override protected float[] trapChances() (:143-149).
	// GUARDED: matched to the empty trapClasses() -> empty.
	std::vector<float> trapChances() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
