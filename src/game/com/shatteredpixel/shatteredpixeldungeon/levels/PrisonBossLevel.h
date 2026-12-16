// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   PrisonBossLevel.java (990 lines)
//
// WHAT THIS IS: the second-region boss floor and the Tengu fight. It is a
// hand-built Level (not a RegularLevel) with a five-stage arena:
//   START        the entrance prison block, hero walks down into Tengu's cell;
//   FIGHT_START  Tengu wakes, the door locks, the level seals;
//   FIGHT_PAUSE  the block is cleared and rebuilt as the small arena (Tengu is
//                held out of the world for one stage);
//   FIGHT_ARENA  Tengu is back in the arena, the map becomes the exit maze;
//   WON          Tengu died and the exit maze is in place.
// The state is driven by progress(), triggered from occupyCell().
//
// PORTED (logic identical):
//   * the constructor colours and viewDistance = 12 (:73-79);
//   * build() (:156-164) and the four map builders setMapStart/setMapPause/
//     setMapArena/setMapEnd (:166-321), including endMap's exact 23x14 stamp;
//   * addCagesToCells() (:382-399) with its seedCurDepth-pinned generator;
//   * progress() (:408-572), all five states;
//   * occupyCell() (:576-595) -- C++ SHADOW of Level's non-virtual method;
//   * createMobs() (:597-600) and addRespawner() (:602-604, null -- SHADOW);
//   * randomRespawnCell(Char) (:731-748);
//   * randomPrisonCellPos()/randomTenguCellPos() (:643-653);
//   * cleanTenguCell() (:655-667);
//   * placeTrapsInTenguCell(float) (:669-729): the 7x7 Patch retry loop, the
//     distance window and the SECRET_TRAP + hidden TenguDartTrap placement
//     (Level.setTrap is unported, so its two-line body -- traps.remove,
//     trap.set, traps.put, GameScene.updateMap -- is reproduced here);
//   * tileName()/tileDesc() (:750-776) through the PrisonLevel bundle;
//   * storeInBundle()/restoreFromBundle() (:122-154) with Java's keys;
//   * getItemsToPreserveFromSealedResurrect() (:628-641): the Level base body
//     is reproduced for the representable part (heaps, stored items, item
//     filtering) and refuses where PinCushion/HeavyBoomerang would be read.
//
// C++ SHADOWS, NOT OVERRIDES (Level declares the members non-virtual):
//   * occupyCell(Char), addRespawner(), seal()/unseal(). Java's PrisonBossLevel
//     does not override seal/unseal; it calls Level's. Level's port bodies abort
//     where the hero/LockedFloor would run, so the exact Java Level.seal()/
//     unseal() body is reproduced here (the CityBossLevel precedent) and the
//     progress() flow calls these shadows. A call through Level& still binds
//     the base body, a documented divergence of the frozen base.
//
// GUARDED (unported dependency, named at the site, never a silent state
// change):
//   * playLevelMusic() (:92-101): Music and Assets are unported.
//   * tilesTex()/waterTex() (:107-115): Assets is unported -> nullptr.
//   * createItems() (:606-626): Bones is unported (Java's null branch), and
//     IronKey is unported with Level::drop a loud stub. The Random.Long()
//     push/pop and the key-position draw are kept so the RNG stream matches
//     Java up to the unrepresentable drop.
//   * setMapEnd()'s IronKey heap sweep (:294-298): no IronKey can exist in
//     this build, so the name comparison is exact but the body never runs.
//   * clearEntities() (:326-357): HeavyBoomerang$CircleBack is unported (no
//     such buff can exist); a non-empty match refuses. Heap::destroy and
//     Mob::destroy ARE ported and run.
//   * the Assets textures of the nested CustomTilemap visuals: FadingTraps
//     (:779-884), ExitVisual (:886-930) and ExitVisualWalls (:932-988) are
//     ported and registered, but TERRAIN_FEATURES / PRISON_EXIT have no C++
//     asset pipeline, so `texture` stays null and CustomTilemap::create()
//     refuses loudly if it is reached (TODO(Assets) at each site). The
//     GameScene.add(vis, wall) calls that would mount them are scene-layer
//     calls (unported); the customTiles/customWalls lists ARE updated exactly
//     like Java.
//   * addVisuals() (:401-406): Level has no `visuals` Group in the port and
//     PrisonLevel::addPrisonVisuals() is unported (PrisonLevel.h).
//   * the VFX/SFX/scene tails (CellEmitter, Speck, Sample, Music, Camera,
//     TargetHealthIndicator, GameScene.flash, sprite kill/place) are skipped
//     at the site; the gameplay halves (Actor add/remove, mobs bookkeeping)
//     run.
//
// CROSS-WAVE NOTE: Tengu.cpp (frozen this wave) has a PrisonBossLevel seam
// that refuses to read the state of the real PrisonBossLevel class and instead
// honours Tengu::setPrisonBossStateForTest. This file cannot change that (and
// must not edit Tengu.h/.cpp), so a Tengu::damage() call while Dungeon.level is
// this level refuses loudly, and the unit test drives the level's own state
// machine directly.
//
// NAME DEVIATIONS: the Java field `state` (and method state()) cannot share a
// name in C++, so the field is `state_`; state() keeps Java's name.
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Actor;
class Char;
namespace mobs {
class Tengu;
}  // namespace mobs
}  // namespace actors
namespace items {
class Item;
}  // namespace items

namespace levels {

class PrisonBossLevel : public Level {
public:
	// Java: public enum State { START, FIGHT_START, FIGHT_PAUSE, FIGHT_ARENA,
	// WON; } (:81-87). ORDER is the save format (Bundle.getEnum falls back to
	// the first constant).
	enum class State {
		START = 0,
		FIGHT_START = 1,
		FIGHT_PAUSE = 2,
		FIGHT_ARENA = 3,
		WON = 4,
	};

	// Java: private static final int ENTRANCE_POS = 10 + 4*32; (:166)
	static constexpr int32_t ENTRANCE_POS = 10 + 4 * 32;

	// The level is 32x32 (:158).
	static constexpr int32_t WIDTH = 32;
	static constexpr int32_t HEIGHT = 32;

	// The fixed geometry Java keeps as private static finals (:167-177,
	// :223, :242, :260-261). Public here so the unit test can address cells
	// symbolically instead of duplicating magic numbers.
	static spd::game::com::watabou::utils::Rect entranceRoom;
	static spd::game::com::watabou::utils::Rect startHallway;
	static std::array<spd::game::com::watabou::utils::Rect, 4> startCells;
	static spd::game::com::watabou::utils::Rect tenguCell;
	static spd::game::com::watabou::utils::Point tenguCellCenter;
	static spd::game::com::watabou::utils::Point tenguCellDoor;
	static spd::game::com::watabou::utils::Rect pauseSafeArea;
	static spd::game::com::watabou::utils::Rect arena;
	static spd::game::com::watabou::utils::Point endStart;
	static spd::game::com::watabou::utils::Point levelExit;

	// Java: private State state; (:89) -- null until build()/restore assigns
	// it. A C++ scoped enum cannot be null; START is the value getEnum falls
	// back to, so an unset save reads the same either way.
	PrisonBossLevel();
	~PrisonBossLevel() override = default;

	const char* javaClassName() const override;

	// Java: public State state() (:103-105)
	State state() const;

	// Java: private Tengu tengu; (:90). Java-private, public for the unit
	// test (the Goo/DM300 convention).
	spd::Ref<actors::mobs::Tengu> tengu;

	// Java: private ArrayList<Item> storedItems = new ArrayList<>(); (:324).
	// Items removed while the map is rebuilt; restored into the level later.
	spd::ArrayList<spd::Ref<items::Item>> storedItems;

	// Java: private boolean[] triggered = new boolean[]{false,false,false,
	// false}; (:574). Only the save format reads it, so its exact Java length
	// semantics matter: restoreFromBundle REPLACES the array.
	std::vector<bool> triggered;

	// Java: @Override public void playLevelMusic() (:92-101). GUARDED.
	void playLevelMusic() override;

	// Java: @Override public String tilesTex() (:107-110) / waterTex()
	// (:112-115). GUARDED: Assets is unported -> nullptr.
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public void storeInBundle(Bundle) (:122-129) /
	// restoreFromBundle(Bundle) (:131-154).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override protected boolean build() (:156-164). Public because
	// the port's Level::build() is public (tests drive it directly).
	bool build() override;

	// Java: @Override protected void createMobs() (:597-600) /
	// createItems() (:606-626).
	void createMobs() override;
	void createItems() override;

	// Java: @Override public Actor addRespawner() (:602-604) -- null.
	// C++ SHADOW of Level::addRespawner() (non-virtual).
	spd::Ref<actors::Actor> addRespawner();

	// Java: public void progress() (:408-572) -- the state machine.
	void progress();

	// Java: @Override public void occupyCell(Char ch) (:576-595).
	// C++ SHADOW of Level::occupyCell (non-virtual).
	void occupyCell(actors::Char& ch);

	// Java's inherited Level.seal()/unseal() (:651-665 of Level.java),
	// reproduced exactly because the port's Level bodies abort at the hero.
	// C++ SHADOWs of Level's non-virtual methods.
	void seal();
	void unseal();

	// Java: public void addCagesToCells() (:382-399)
	void addCagesToCells();

	// Java: public int randomTenguCellPos() (:650-653)
	int randomTenguCellPos();

	// Java: public void cleanTenguCell() (:655-667)
	void cleanTenguCell();

	// Java: public void placeTrapsInTenguCell(float fill) (:669-729)
	void placeTrapsInTenguCell(float fill);

	// Java: @Override public int randomRespawnCell(Char ch) (:731-748)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public ArrayList<Item>
	//     getItemsToPreserveFromSealedResurrect() (:628-641).
	// C++ SHADOW: Level declares the method non-virtual in the port.
	spd::ArrayList<spd::Ref<items::Item>>
	getItemsToPreserveFromSealedResurrect();

	// Java: @Override public String tileName(int tile) (:750-761) /
	// tileDesc(int tile) (:763-776).
	spd::String tileName(int tile) override;
	spd::String tileDesc(int tile) override;

	// -------------------------------------------------------------------
	// Nested CustomTilemap visuals (:779-988).
	// -------------------------------------------------------------------

	// Java: public static class FadingTraps extends CustomTilemap (:779-884).
	// Paints the trap markers over Tengu's cell and fades them out.
	//
	// OWNERSHIP: Ref-owned like every Bundlable (registry/customTiles). It
	// derives enable_shared_from_this because Java's anonymous Actor in
	// setFade() captured the outer instance; selfRef() is the Ref Java's GC
	// provided (the Buff::selfRef rule).
	class FadingTraps : public tiles::CustomTilemap,
	                    public std::enable_shared_from_this<FadingTraps> {
	public:
		// Java's instance initializer (:781-783).
		FadingTraps();
		~FadingTraps() override = default;

		// Java: public void setCoveringArea(Rect area) (:791-798)
		void setCoveringArea(
			const spd::game::com::watabou::utils::Rect& a);

		// Java: @Override public Tilemap create() (:800-824)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public String name(int tileX, int tileY) (:826-833)
		const char* name(int x, int y) override;
		// Java: @Override public String desc(int tileX, int tileY) (:835-842)
		const char* desc(int x, int y) override;

		const char* javaClassName() const override;

		// Java: Rect area; (:785) -- package-private there.
		spd::game::com::watabou::utils::Rect area;

	private:
		// Java's outer class may read the nested class's private members.
		friend class PrisonBossLevel;

		// Java: private float fadeDuration = 1f; (:787)
		float fadeDuration = 1.0f;
		// Java: private float initialAlpha = .4f; (:788)
		float initialAlpha = 0.4f;
		// Java: private float fadeDelay = 1f; (:789)
		float fadeDelay = 1.0f;

		// The Ref Java passed as `this` (the Buff::selfRef rule).
		spd::Ref<FadingTraps> selfRef();

		// Java: private void setFade() (:844-875)
		void setFade();
		// Java: private void remove() (:877-882)
		void remove();

		// titleCase()/Trap.desc() return a Java String; the C++ pointer must
		// outlive the call.
		spd::String nameText_;
		spd::String descText_;

		// Java's anonymous Actor and AlphaTweener in setFade().
		class FadeActor;
		class FadeTweener;
	};

	// Java: public static class ExitVisual extends CustomTilemap (:886-930).
	class ExitVisual : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:888-893).
		ExitVisual();
		~ExitVisual() override = default;

		// Java: final int TEX_WIDTH = 256; (:895). An instance final field
		// with no per-object state; the port keeps it as a class constant
		// (the VaultFinalRoom::MarkerTiles rule).
		static constexpr int TEX_WIDTH = 256;

		// Java: @Override public Tilemap create() (:911-920)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public void restoreFromBundle(Bundle bundle)
		// (:922-929)
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
	};

	// Java: public static class ExitVisualWalls extends CustomTilemap
	// (:932-988).
	class ExitVisualWalls : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:934-939).
		ExitVisualWalls();
		~ExitVisualWalls() override = default;

		// Java: final int TEX_WIDTH = 256; (:941) -- see ExitVisual.
		static constexpr int TEX_WIDTH = 256;

		// Java: @Override public Tilemap create() (:968-977)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public void restoreFromBundle(Bundle bundle)
		// (:979-986)
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
	};

private:
	// Java: private State state; (:89), renamed state_ (see the header note).
	State state_ = State::START;

	// Java: private void setMapStart() (:179-220) / setMapPause() (:225-240) /
	// setMapArena() (:244-252) / setMapEnd() (:288-321).
	void setMapStart();
	void setMapPause();
	void setMapArena();
	void setMapEnd();

	// Java: private void clearEntities(Rect safeArea) (:326-357). Java passes
	// null for "no safe area"; a null pointer is that null.
	void clearEntities(const spd::game::com::watabou::utils::Rect* safeArea);

	// Java: private void cleanMapState() (:359-380)
	void cleanMapState();

	// Java: private int randomPrisonCellPos() (:643-648)
	int randomPrisonCellPos();
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
