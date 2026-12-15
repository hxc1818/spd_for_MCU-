// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.RatKingRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/RatKingRoom.java (258 lines)
//
// WHAT THIS IS: the Rat King's hidden 7x7 throne room. It never connects to
// the sewer boss entrance, refuses water/grass/traps, paints a statue ring
// with a pillow in the middle, layers three CustomTilemaps (carpet, statue
// deco, statue overhang), spawns the Rat King and scatters gold.
//
// PORTED
//   * canConnect(Room): the SewerBossEntranceRoom exclusion plus the base
//     geometry (a C++ SHADOW, see below).
//   * canPlaceWater()/canPlaceGrass()/canPlaceTrap(): false.
//   * minWidth()/maxWidth()/minHeight()/maxHeight(): 7.
//   * paint(): the three Painter fills, the HIDDEN entrance, the eight
//     statue cells (only those at distance >= 2 from the door), the three
//     custom-tilemap layers, the Rat King spawn and the gold loop.
//   * The three nested CustomTilemap classes, including their name()/desc()
//     examine text.
//
// REPRESENTATION DECISIONS
//   * Java overrides Room.canConnect(Room), but the port's Room declares it
//     non-virtual: canConnect(Room&) here is a C++ SHADOW with the same
//     signature (the documented does-not-override pattern). A
//     using-declaration keeps Java's other canConnect overloads visible.
//   * `r instanceof SewerBossEntranceRoom`: -fno-rtti has no downcast, and
//     SewerBossEntranceRoom does not override isInstanceOf (its chain only
//     names EntranceRoom), so the exact javaClassName() is compared. Java
//     has no subclass of it, so exact equality is `instanceof` here.
//   * RatKing is not ported at this commit. It is resolved through the class
//     registry (spd::findClass + spd::newInstance) and adopted as its
//     existing base Mob, exactly like Java's `new RatKing()`; the registry
//     stub aborts loudly with the Java name.
//   * Carpet (tiles/custom/Carpet) is not ported either; the same registry
//     route builds it as its existing base CustomTilemap.
//   * CustomTilemap::create() is NOT virtual in the C++ port, so the nested
//     classes cannot override Java's create()/image(); both are pure visual
//     tilemap construction (the port keeps the base behaviour). Their
//     name()/desc() overrides ARE ported.
//
// UNPORTED DEPENDENCIES: RatKing and Carpet (registry stubs at this commit).
#pragma once

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace messages {
struct MessageClass;
}  // namespace messages

namespace levels {
namespace rooms {
namespace secret {

class RatKingRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"RatKingRoom";

	RatKingRoom() = default;
	~RatKingRoom() override = default;

	// Java: @Override public boolean canConnect(Room r) (:43-47)
	using Room::canConnect;
	bool canConnect(Room& r) const;

	// Java: @Override public boolean canPlaceWater(Point p) (:49-52) /
	// canPlaceGrass (:54-57) / canPlaceTrap (:59-62)
	bool canPlaceWater(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceGrass(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceTrap(
		const spd::game::com::watabou::utils::Point& p) const override;

	// Java: @Override public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:65-69) -- internal size forced to 7x7.
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: public void paint(Level level) (:71-127)
	void paint(Level& level) override;

	// -fno-rtti type test: true for RatKingRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

	// ------------------------------------------------------------------
	// Java's nested CustomTilemap classes (:129-257).
	//
	// Java's create()/image() build noosa visuals; create() is not virtual
	// in the C++ CustomTilemap and the headless build has no textures, so
	// only the examine text is ported. name()/desc() return const char* in
	// the port, so the message String is cached in a member and stays valid
	// until the next call.
	// ------------------------------------------------------------------
	class RatKingRoomDeco : public tiles::CustomTilemap {
	public:
		RatKingRoomDeco() = default;
		~RatKingRoomDeco() override = default;

		// Java: @Override public String name(int tileX, int tileY) (:174-184) /
		// desc (:186-196)
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;

		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();

	private:
		spd::String text_;
	};

	class RatKingStatues : public tiles::CustomTilemap {
	public:
		RatKingStatues() = default;
		~RatKingStatues() override = default;

		const char* javaClassName() const override;
	};

	class StatueOverhang : public tiles::CustomTilemap {
	public:
		StatueOverhang() = default;
		~StatueOverhang() override = default;

		const char* javaClassName() const override;
	};
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
