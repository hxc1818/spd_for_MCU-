// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultFinalRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultFinalRoom.java (683 lines)
//
// WHAT THIS IS: the vault's 21x21 exit room. It paints an elliptical arena, an
// entry corridor and a treasure strip with seven pedestals, places the imp
// statue and the imp's reward options, remembers the two magic doors, and
// tracks the hero's approach to spawn the elemental boss and lock the doors.
//
// REPRESENTATION DECISIONS
//   * Java's `public Point entryDoor/lockedDoor` are nullable. Point has no
//     null in C++, so std::optional<Point> carries Java's null; storeInBundle
//     and processHeroStep throw the NullPointerException Java would hit when
//     they are empty.
//   * Java's local `Door entrance = entrance()` collides with the method in
//     C++ (the local name would hide it inside its own initialiser), so the
//     local is `entranceDoor`.
//   * The nested visuals' `image()` overrides are C++ SHADOWS: the frozen
//     CustomTilemap declares image() non-virtual. A direct call on the nested
//     object behaves exactly like Java; a call through CustomTilemap& binds
//     the base (the documented limitation of the frozen base).
//
// PORTED: the nested MarkerTiles, FinalRoomDoor, FinalRoomDoorOverhang and
// VaultTreasure CustomTilemaps (registered on customTiles/customWalls exactly
// like Java), the Carpet over the entry corridor with its pedestal overrides,
// and the treasure-spot list construction.
//
// UNPORTED (TODO at each site in the .cpp): the item drops (Level::drop is a
// loud stub; Imp.Quest.rewardOptions is cleared only after its drops), the
// elemental-boss spawn and door locking in processHeroStep (VaultBossElemental
// is ported but GameScene.updateMap does not exist in the headless port), and
// the render-thread preparation warning (ShatteredPixelDungeon/ImpSprite).
// Java's canConnect(Point)/canConnect(Room) overrides cannot be represented:
// Room::canConnect is non-virtual in the C++ base.
//
// The nested visuals' `texture` is Assets.Environment.CITY_QUEST, which is
// unported: it stays null, so CustomTilemap::create() refuses loudly when
// reached (the WeakFloorRoom::HiddenWell policy).
#pragma once

#include <optional>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/utils/Point.h"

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

namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultFinalRoom : public special::SpecialRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultFinalRoom";

	VaultFinalRoom() = default;
	~VaultFinalRoom() override = default;

	// Java: @Override public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:68-86) -- always 21x21.
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: @Override public boolean isExit() { return true; } (:88-91)
	bool isExit() const override;

	// Java: @Override public boolean canPlaceGrass/Water/Item (:124-137)
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

	// Java: public Point entryDoor; public Point lockedDoor; (:139-140)
	std::optional<spd::game::com::watabou::utils::Point> entryDoor;
	std::optional<spd::game::com::watabou::utils::Point> lockedDoor;

	// Java: @Override public void paint(Level level) (:142-261)
	void paint(Level& level) override;

	// Java: public void processHeroStep(Hero hero) (:266-363). PARTIAL: the
	// distance/warn-state chain is ported; the boss branch is documented in
	// the .cpp.
	void processHeroStep(actors::hero::Hero& hero);

	// Java: public boolean elementalWasSummoned() (:365-367)
	bool elementalWasSummoned() const;

	// Java: public void unlock() (:369-381). PARTIAL: the door terrain and the
	// ring identification are ported; GameScene.updateMap is unported.
	void unlock();

	// Java: @Override public void storeInBundle(Bundle) (:390-402)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle) (:404-418)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Registry identity.
	const char* javaClassName() const override;

	// Java: public static class MarkerTiles extends CustomTilemap (:420-472)
	class MarkerTiles : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:422-425).
		MarkerTiles();
		~MarkerTiles() override = default;

		// Java: final int TEX_WIDTH = 256; (:427). An instance final field
		// with no per-object state; the port keeps it as a class constant.
		static constexpr int TEX_WIDTH = 256;

		// Java: @Override public Tilemap create() (:429-434)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:436-447).
		// C++ SHADOW: CustomTilemap::image is non-virtual (see the .h note).
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

		// Java: @Override public String name(int tileX, int tileY) (:449-452)
		const char* name(int x, int y) override;
		// Java: @Override public String desc(int tileX, int tileY) (:454-457)
		const char* desc(int x, int y) override;

		// Java: @Override public void restoreFromBundle(Bundle bundle)
		// (:459-470)
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
	};

	// Java: public static class FinalRoomDoor extends CustomTilemap
	// (:473-555)
	class FinalRoomDoor : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:475-478).
		FinalRoomDoor();
		~FinalRoomDoor() override = default;

		// Java: @Override public Tilemap create() (:480-487)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:527-540).
		// C++ SHADOW: CustomTilemap::image is non-virtual.
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

		// Java: @Override public String desc(int tileX, int tileY) (:542-553)
		const char* desc(int x, int y) override;

		const char* javaClassName() const override;

	protected:
		// Java: @Override protected boolean updateCell(int cell, int[] data)
		// (:489-493)
		bool updateCell(int cell, std::vector<int>& data) override;
		// Java: @Override protected void updateAll(int[] data) (:495-525)
		void updateAll(std::vector<int>& data) override;
	};

	// Java: public static class FinalRoomDoorOverhang extends CustomTilemap
	// (:556-618)
	class FinalRoomDoorOverhang : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:558-562).
		FinalRoomDoorOverhang();
		~FinalRoomDoorOverhang() override = default;

		// Java: @Override public Tilemap create() (:564-571)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		const char* javaClassName() const override;

	protected:
		// Java: @Override protected boolean updateCell(int cell, int[] data)
		// (:573-577)
		bool updateCell(int cell, std::vector<int>& data) override;
		// Java: @Override protected void updateAll(int[] data) (:579-615)
		void updateAll(std::vector<int>& data) override;
	};

	// Java: public static class VaultTreasure extends CustomTilemap
	// (:619-683)
	class VaultTreasure : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:621-623).
		VaultTreasure();
		~VaultTreasure() override = default;

		// Java: @Override public Tilemap create() (:625-663)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:665-671).
		// C++ SHADOW: CustomTilemap::image is non-virtual.
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

		// Java: @Override public String desc(int tileX, int tileY) (:673-681)
		const char* desc(int x, int y) override;

		const char* javaClassName() const override;
	};

private:
	// Java: private int warnState = 0; private boolean lockTriggered = false;
	// (:263-264)
	int warnState = 0;
	bool lockTriggered = false;
};

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
