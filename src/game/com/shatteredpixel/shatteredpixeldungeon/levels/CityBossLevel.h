// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   CityBossLevel.java (833 lines)
//
// WHAT THIS IS: the fourth-region boss floor. It is a hand-built Level (not a
// RegularLevel): build() paints the entrance room, the Dwarf King's throne
// arena and the exit hallway with the Imp shop, and seal() locks the door
// behind the hero, drops the Dwarf King on his throne and wakes him.
//
// WHAT IS PORTED
//   * the constructor colours (:61-64) and the static arena geometry
//     (:66-86): throne and the four summoning pedestals, derived from
//     arena.center() exactly like Java. The arena is 13x13 (both spans odd),
//     so Rect.center() takes no Random draw and the values are compile-time;
//   * build() (:134-230): the entrance room's walls/bookshelves/statues, the
//     throne arena diamond plus carpet, statues and pedestals, the locked top
//     door, the chasm exit hallway with its REGULAR_EXIT transition, the Imp
//     shop box (geometry only, see GUARDED), the CityPainter decoration pass
//     and the eight 2x2 pillars;
//   * getSummoningPos()/getKing() (:232-261) over the real pedestals and the
//     ported DwarfKing.Summoning buffs;
//   * createMobs() (:263-265, empty in Java -- the king is spawned by seal()),
//     addRespawner() (:267-269, null) and createItems()'s generator push/pop
//     (:271-285, bones remains a TODO seam);
//   * randomRespawnCell(Char) (:287-304);
//   * occupyCell()'s seal trigger (:315-323), seal() (:325-365) and unseal()
//     (:367-393) to the extent the ported world allows;
//   * tileName()/tileDesc() (:402-439) via the CityLevel message bundle;
//   * the three nested CustomTilemap visuals (:455-832): CustomGroundVisuals
//     (create()'s ground/stairs/carpet data, allowWater(), name()/desc()),
//     CustomTerrainVisuals (create(), image() = null) and CustomWallVisuals
//     (create()); build() registers them on customTiles/customTerrain/
//     customWalls exactly like Java (:217-227). Their CITY_BOSS texture is
//     the unported asset, so create() refuses loudly until Assets exists;
//   * storeInBundle()/restoreFromBundle() (:118-131) with Java's "imp_shop"
//     key, and the class registration (plus the nested classes').
//
// C++ SHADOWS, NOT OVERRIDES (frozen bases declare the member non-virtual):
//   * seal()/unseal(): Level.h declares both non-virtual (and its seal/unseal
//     bodies are loud stubs because Level cannot reach the hero). Java's
//     super.seal()/super.unseal() body -- the `locked` flag plus the
//     LockedFloor buff -- is reproduced here, where Dungeon::heroChar() and
//     the ported LockedFloor make it expressible.
//   * occupyCell(Char): Level.h declares it non-virtual. The trigger is
//     exact when called through a CityBossLevel; a call through Level&
//     (e.g. from Char::move) still reaches Level::occupyCell, a documented
//     divergence of the frozen base.
//   * invalidHeroPos(int): Level.h declares it non-virtual, same policy.
//
// GUARDED (unported dependency, documented at the site, never a silent skip)
//   * Imp and ImpShopRoom are not ported. The Imp-shop box is represented by a
//     ported ShopRoom stand-in so build() keeps its exact map geometry and RNG
//     (Room.center()); ImpShopRoom.paint() only generates the (unported) shop
//     stock and changes no tile, so it is skipped -- which also drops its RNG
//     draws (the CityPainter stream after it therefore differs from Java for
//     the same seed; geometry does not depend on the seed). spawnShop()'s
//     Imp.Quest.earnedShop() branches in unseal()/restoreFromBundle() are
//     documented no-ops: there is no Imp quest state to read in this build.
//   * playLevelMusic() (:90-104): Music/Assets are not ported (no audio
//     layer); Level's is a no-op too.
//   * tilesTex()/waterTex() (:106-114): Assets is not ported -> nullptr.
//   * createItems() (:271-285): the bones-remains branch is a TODO(Wave 55
//     lane B) seam (Bones::get() is ported, but this level's tests don't
//     configure FileUtils' default root); the Random.Long() generator
//     push/pop is kept.
//   - seal()'s GameScene.updateMap, sprite alpha/tween and Music calls, and
//     unseal()'s Music fade: the noosa scene/audio layers are unported. The
//     heap relocation at the door IS wired now.
//   * addVisuals()/addWallVisuals() (:441-453): Level has no `visuals`/
//     `wallVisuals` Group yet, so there is nothing to add there. The nested
//     CustomTilemap visuals (:455-832) ARE ported (CustomGroundVisuals/
//     CustomTerrainVisuals/CustomWallVisuals) and build() registers them in
//     customTiles/customTerrain/customWalls exactly like Java (:217-227).
//     Assets.Environment.CITY_BOSS is unported, so their texture stays null
//     and CustomTilemap::create() refuses loudly if it is ever asked to draw.
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

namespace rooms {
namespace special {
class ShopRoom;
}  // namespace special
}  // namespace rooms

class CityBossLevel : public Level {
public:
	// Java: private static int WIDTH = 15; private static int HEIGHT = 48;
	// (:66-67). Java's fields are mutable but never written; constexpr here.
	static constexpr int WIDTH = 15;
	static constexpr int HEIGHT = 48;

	// Java: private static final Rect arena = new Rect(1, 25, 14, 38); (:70).
	// The other two rects (entry, end) are file-local in the .cpp.
	static constexpr int ARENA_LEFT = 1;
	static constexpr int ARENA_TOP = 25;
	static constexpr int ARENA_RIGHT = 14;
	static constexpr int ARENA_BOTTOM = 38;

	// Java: private static final int bottomDoor = 7 + (arena.bottom-1)*15;
	// private static final int topDoor = 7 + arena.top*15; (:73-74).
	// Public for the test, which checks the seal/unseal door states.
	static constexpr int bottomDoor = 7 + (ARENA_BOTTOM - 1) * WIDTH;
	static constexpr int topDoor = 7 + ARENA_TOP * WIDTH;

	// Java: public static final int throne; (:76) and private static final
	// int[] pedestals (:77), computed by the static initializer (:79-86) from
	// arena.center(). Both dimensions of the arena are odd, so center() draws
	// no random numbers; the values are constants (see the .cpp). pedestals is
	// public for the test (Guard::chainsUsed convention).
	static const int throne;
	static const int pedestals[4];

	// Java: the instance initializer (:61-64) sets color1/color2.
	CityBossLevel();
	~CityBossLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:90-104). GUARDED.
	void playLevelMusic() override;

	// Java: @Override public String tilesTex() (:106-109) /
	// public String waterTex() (:111-114). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public void storeInBundle(Bundle) (:118-122) /
	// restoreFromBundle(Bundle) (:124-131).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override protected boolean build() (:134-230). Public because
	// the port's Level::build() is public (tests drive it directly).
	bool build() override;

	// Java: @Override protected void createMobs() (:263-265) -- empty.
	void createMobs() override;
	// Java: public Actor addRespawner() (:267-269) -- null. C++ SHADOW of
	// Level::addRespawner().
	spd::Ref<actors::Actor> addRespawner();
	// Java: @Override protected void createItems() (:271-285). PARTIAL: the
	// bones-remains branch is a TODO(Wave 55 lane B) seam.
	void createItems() override;

	// --------------------------------------------------------------- doors
	// Java: @Override public void seal() (:325-365).
	// C++ SHADOW of Level::seal() (see the header note).
	void seal();
	// Java: @Override public void unseal() (:367-393).
	// C++ SHADOW of Level::unseal().
	void unseal();

	// Java: @Override public void occupyCell(Char ch) (:315-323).
	// C++ SHADOW of Level::occupyCell().
	void occupyCell(actors::Char& ch);

	// Java: @Override public boolean invalidHeroPos(int tile) (:306-313).
	// C++ SHADOW of Level::invalidHeroPos().
	bool invalidHeroPos(int tile) const;

	// Java: @Override public int randomRespawnCell(Char ch) (:287-304)
	int randomRespawnCell(actors::Char* ch) override;

	// ------------------------------------------------------- arena helpers
	// Java: public int getSummoningPos() (:232-254) -- a random pedestal
	// without an inbound Summoning, or -1.
	int getSummoningPos();
	// Java: private Mob getKing() (:256-261). Public for the unit test.
	spd::Ref<actors::mobs::Mob> getKing();

	// Java: @Override public String tileName(int tile) (:402-415) /
	// public String tileDesc(int tile) (:417-439)
	spd::String tileName(int tile) override;
	spd::String tileDesc(int tile) override;

	// ---------------------------------------------------- custom tilemaps
	// The three nested CustomTilemap visuals (:455-832). Their texture is
	// Assets.Environment.CITY_BOSS, which is unported (TODO at each
	// constructor), so create() refuses loudly until Assets exists.

	// Java: public static class CustomGroundVisuals extends CustomTilemap
	// (:455-678)
	class CustomGroundVisuals : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:457-461).
		CustomGroundVisuals();
		~CustomGroundVisuals() override = default;

		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:465-617)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public boolean allowWater(int tileX, int tileY)
		// (:619-629). C++ SHADOW: CustomTilemap::allowWater is non-virtual.
		bool allowWater(int x, int y);

		// Java: @Override public String name/desc(int tileX, int tileY)
		// (:631-677)
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;

	private:
		// Java: private static final int STAIR_ROWS = 7; (:463)
		static constexpr int STAIR_ROWS = 7;

		// Messages.get(...) returns a String; name()/desc() return Java's
		// null or a stable pointer, so the text is cached here (Carpet's
		// convention).
		spd::String nameText_;
		spd::String descText_;
	};

	// Java: public static class CustomTerrainVisuals extends CustomTilemap
	// (:680-754)
	class CustomTerrainVisuals : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:682-686).
		CustomTerrainVisuals();
		~CustomTerrainVisuals() override = default;

		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:688-748)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:750-753)
		// C++ SHADOW: CustomTilemap::image is non-virtual.
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);
	};

	// Java: public static class CustomWallVisuals extends CustomTilemap
	// (:756-832)
	class CustomWallVisuals : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:757-761).
		CustomWallVisuals();
		~CustomWallVisuals() override = default;

		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:763-831)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;
	};

	// Java: private ImpShopRoom impShop; (:88). ImpShopRoom is unported; this
	// is the ported ShopRoom base as a geometry stand-in (its rect, center()
	// and save fields are ImpShopRoom's). Public for the unit test.
	spd::Ref<rooms::special::ShopRoom> impShop;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
