// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.DemonSpawnerRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/DemonSpawnerRoom.java (124 lines)
//
// WHAT THIS IS: the demon-spawner vault. It walls itself, unlocks the
// entrance, places one DemonSpawner at the centre (counting it in
// Statistics.spawnersAlive), and adds the nested CustomFloor tilemap that
// draws the halls floor around it.
//
// PORTED
//   * paint() (:37-60): the painting, the DemonSpawner construction and
//     placement (DemonSpawner IS ported in this worktree), the statistics
//     counter and the CustomFloor registration on level.customTiles.
//   * connect(Room) (:62-67): refuses an exit room, else delegates.
//   * canPlaceTrap/canPlaceWater/canPlaceGrass (:69-82): all false.
//   * the nested CustomFloor's create() data loop (:90-121): it reads the
//     level map, the mobs on it and Statistics.amuletObtained, all ported.
//
// REPRESENTATION DECISIONS
//   * `Dungeon.level.findMob(cell) instanceof DemonSpawner` is an exact class
//     test in Java (DemonSpawner has no subclasses). Mob has no isInstanceOf
//     seam, so the port compares javaClassName() with DemonSpawner's exact
//     name -- the same answer, documented at the site.
//   * `texture = Assets.Environment.HALLS_SP` (:87) is a TODO: Assets is not
//     ported, so CustomTilemap::texture stays null and CustomTilemap::create()
//     refuses loudly when reached.
//   * CustomTilemap::create() is non-virtual in the port, so CustomFloor's
//     create() SHADOWS it (Mob::beckon rule). No ported caller dispatches
//     through a CustomTilemap& today.
//   * connect(Room) is a SHADOW too: Room::connect is non-virtual in the
//     port. Direct calls on a DemonSpawnerRoom behave exactly like Java.
//
// UNPORTED DEPENDENCIES: Assets (the custom floor texture) and the visual
// Tilemap upload behind CustomTilemap::create (already guarded there).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

class DemonSpawnerRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"DemonSpawnerRoom";

	// Java: public static class CustomFloor extends CustomTilemap (:84-123).
	class CustomFloor : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:86-88) only assigns the texture;
		// see the TODO in the .cpp.
		CustomFloor();
		~CustomFloor() override = default;

		// Java: @Override public Tilemap create() (:90-121). SHADOW of the
		// non-virtual CustomTilemap::create (see the header note).
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create();

		// Registry identity.
		const char* javaClassName() const override;
	};

	DemonSpawnerRoom() = default;
	~DemonSpawnerRoom() override = default;

	// Java: @Override public void paint(Level level) (:37-60)
	void paint(Level& level) override;

	// Java: @Override public boolean connect(Room room) (:62-67). SHADOW of
	// the non-virtual Room::connect (see the header note).
	bool connect(Room& room);

	// Java: @Override public boolean canPlaceTrap/Water/Grass(Point p)
	// (:69-82) -- all false.
	bool canPlaceTrap(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceWater(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceGrass(
		const spd::game::com::watabou::utils::Point& p) const override;

	// -fno-rtti type test: true for DemonSpawnerRoom, SpecialRoom and Room.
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
