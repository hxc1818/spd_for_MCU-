// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   CavesBossLevel.java (988 lines)
//
// WHAT THIS IS: the Caves boss arena -- the hand-built 33x42 arena around the
// DM-300 fight: the entrance maze and four corner pieces, the elliptical main
// arena with its water/trap patching, the locked gate, the four pylon sockets
// and the PylonEnergy blob DM-300's pylons feed. The level seals when the hero
// approaches a pylon (spawning DM-300), and unseals when the boss dies.
//
// PORTED (logic identical):
//   * build() (:116-194): the gate and arena fills, the Patch water pass with
//     the STRONGER_BOSSES-aware trap draw, buildEntrance()/buildCorners(), the
//     CavesPainter pass, the exit area, both LevelTransitions and the
//     reachability check of all four pylon sockets from the entrance.
//   * createMobs() (:207-214): one Pylon per socket. (DM-300 itself is spawned
//     by seal(), exactly like Java.)
//   * addRespawner() (:216-219) -- null.
//   * randomRespawnCell(Char) (:237-254).
//   * setCellToWater() (:256-265) -- the pylon-distance veto. C++ SHADOW of
//     Level's non-virtual method (Java @Override).
//   * invalidHeroPos() (:267-279) -- C++ SHADOW of Level's non-virtual method.
//   * occupyCell() (:281-295) -- seal-on-approach. C++ SHADOW of Level's
//     non-virtual method.
//   * seal()/unseal() (:297-380) -- the entrance wall, the DM-300 spawn, the
//     gate opening and the PylonEnergy clear. C++ SHADOWs of Level's
//     non-virtual methods; the base bodies keep their own unported guards.
//   * activatePylon()/eliminatePylon() (:382-426).
//   * tileName()/tileDesc() (:428-474) via the CavesLevel/CityLevel bundles.
//   * restoreFromBundle() (:196-205).
//   * the nested PylonEnergy Blob (:888-987): evolve() (water spread, damage,
//     hero score), fullyClear(), tileDesc() and use().
//
// GUARDED (unported dependency, named at the site, never a silent state
// change):
//   * playLevelMusic() (:80-94): Music/Assets/BossHealthBar are unported.
//   * tilesTex()/waterTex() (:96-104): Assets is unported -> nullptr, the base
//     class's safe value (SewerLevel/CavesLevel precedent).
//   * the CustomTilemap visual subclasses (CityEntrance, EntranceTerrain,
//     EntranceOverhang, ArenaVisuals, :652-886): CustomTilemap and the noosa
//     tilemap/emitter layer are unported, so no fake tilemap is invented and
//     `customArenaVisuals` does not exist. Level's customTiles lists stay
//     empty; Level::restoreFromBundle refuses a non-empty one.
//   * createItems() (:221-235): Bones is unported; the representable body is
//     exactly Java's generator push/pop around a null Bones.get().
//   * seal()'s heap relocation and sprite placement, unseal()'s ArenaVisuals
//     update and music fade, the CellEmitter/Sample VFX-SFX and the
//     GameScene.add(boss) scene tail (sprite + Actor.addDelayed +
//     spendToWhole) are unported; each is named where Java touches it.
//   * PylonEnergy's DIRECTED_SPARKS emitter factory and energySourceSprite
//     spark attraction: the BlobEmitter/SparkParticle layer is unported.
//
// NOT IN THIS SPD VERSION: the task brief mentions destroy()/wallBlocking/
// setMap diggable logic, but CavesBossLevel.java v4.0.3 has no such override
// (diggableArea is only read by DM300.getCloser()). Nothing is invented here.
//
// NAME DEVIATIONS: none. Java's private WIDTH/HEIGHT are constants here.
//
// SHADOWING CAVEAT: Level declares invalidHeroPos(), occupyCell(), seal(),
// unseal() and setCellToWater() NON-virtual, so a call made through a Level&
// (Char::move -> Level::occupyCell, DM300::die -> Level::unseal,
// Dungeon::switchLevel -> Level::invalidHeroPos) binds the base body, exactly
// like Pylon::beckon. The CavesBossLevel bodies here run on direct
// CavesBossLevel calls, which is what the unit test drives.
//
// CROSS-WAVE NOTE: DM300.cpp and Pylon.cpp are frozen for this wave. Their
// dotted-name guards still refuse CavesBossLevel::activatePylon,
// CavesBossLevel::eliminatePylon and PylonEnergy volume lookups, even though
// this file now provides them.
#pragma once

#include <array>
#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace sprites {
// Unported dependency (the sprite package); only a pointer is stored.
class CharSprite;
}  // namespace sprites
}  // namespace actors

namespace levels {

class CavesBossLevel : public Level {
public:
	CavesBossLevel();
	~CavesBossLevel() override = default;

	const char* javaClassName() const override;

	// Java: private static int WIDTH = 33; HEIGHT = 42; (:106-107)
	static constexpr int32_t WIDTH = 33;
	static constexpr int32_t HEIGHT = 42;

	// Java (:109-112). Public and mutable exactly like Java's static fields.
	static spd::game::com::watabou::utils::Rect diggableArea;
	static spd::game::com::watabou::utils::Rect mainArena;
	static spd::game::com::watabou::utils::Rect gate;
	static std::array<int32_t, 4> pylonPositions;

	// Java: @Override public void playLevelMusic() (:80-94). GUARDED: audio
	// is unported.
	void playLevelMusic() override;

	// Java: @Override public String tilesTex() (:96-99) / waterTex()
	// (:101-104). GUARDED: Assets is unported -> nullptr.
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public boolean invalidHeroPos(int tile) (:267-279).
	// C++ SHADOW, NOT AN OVERRIDE: Level::invalidHeroPos is non-virtual.
	bool invalidHeroPos(int tile) const;

	// Java: @Override public void occupyCell(Char ch) (:281-295).
	// C++ SHADOW of Level's non-virtual occupyCell.
	void occupyCell(actors::Char& ch);

	// Java: @Override public void seal() (:297-346) / unseal() (:348-380).
	// C++ SHADOWs of Level's non-virtual methods: the base body runs first and
	// keeps its own unported guards (LockedFloor affect/detach).
	void seal();
	void unseal();

	// Java: public void activatePylon() (:382-409) / eliminatePylon()
	// (:411-426).
	void activatePylon();
	void eliminatePylon();

	// Java: @Override public String tileName(int tile) (:428-446) /
	// tileDesc(int tile) (:448-474).
	spd::String tileName(int tile) override;
	spd::String tileDesc(int tile) override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:196-205).
	// The Java body re-finds ArenaVisuals in customTiles; with the visual
	// layer unported there is nothing to re-find.
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public Actor addRespawner() (:216-219) -- returns null.
	// C++ SHADOW of Level::addRespawner() (non-virtual).
	spd::Ref<actors::Actor> addRespawner();

	// Java: @Override public int randomRespawnCell(Char ch) (:237-254).
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public boolean setCellToWater(boolean includeTraps,
	// int cell) (:256-265). C++ SHADOW of Level's non-virtual method.
	bool setCellToWater(bool includeTraps, int cell);

	// Java: public static class PylonEnergy extends Blob (:888-987).
	class PylonEnergy;

	// Java: @Override protected void createMobs() (:207-214) / createItems()
	// (:221-235). Public like the ported Level declarations.
	void createMobs() override;
	void createItems() override;

protected:
	// Java: @Override protected boolean build() (:116-194).
	bool build() override;

private:
	// Java: private void buildEntrance() (:543-567) / buildCorners()
	// (:628-646).
	void buildEntrance();
	void buildCorners();
};

// Java (:888): public static class PylonEnergy extends Blob.
class CavesBossLevel::PylonEnergy : public actors::blobs::Blob {
public:
	PylonEnergy() = default;
	~PylonEnergy() override = default;

	// -fno-rtti identity (Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: @Override public void use( BlobEmitter emitter ) (:980-985).
	// GUARDED: the emitter/particle layer is unported; the base stores the
	// pointer and the spark factory is documented at the site.
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:975-978).
	spd::String tileDesc() override;

	// Java: @Override public void fullyClear() (:934-938).
	void fullyClear() override;

	// Java: private static CharSprite energySourceSprite = null; (:940).
	// The sprite package is unported, so it is always null here; any other
	// value can only come from a future sprite port.
	static actors::sprites::CharSprite* energySourceSprite;

protected:
	// Java: @Override protected void evolve() (:890-932).
	void evolve() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
