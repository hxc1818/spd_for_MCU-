// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   GameScene.java
//
// WHAT THIS IS
//   The in-game screen: the ordered scene groups (terrain, heaps, mobs,
//   effects, ui), a deterministic placeholder tilemap, a hero marker, the
//   real HUD panes (StatusPane, Toolbar, GameLog, AttackIndicator), the modal
//   Window helpers (WndBag/WndGame/WndSettings open helpers included), and
//   the scene lifecycle (create/update/destroy/onBackPressed).
//
// PORT NOTES
//   * Java bails out through TitleScene.class. The fallback is a factory
//     seam (setFallbackSceneFactory) with no dependency on a concrete scene.
//   * The tilemap is one Image over a procedurally filled Bitmap. Java's
//     DungeonTerrainTilemap / walls / fog / occlusion stack is not ported;
//     updateMap() rebuilds the placeholder from Level::map. The CellSelector
//     is attached to a hidden placeholder DungeonTilemap that mirrors the level
//     grid for its screen<->cell math (the visible layer stays the Image).
//   * flash() records the colour and counts calls instead of fading: Java
//     posts the fade to the render thread, and the visual layer has no flash
//     overlay yet.
//   * ready() now resets the cell selector to its default listener and clears
//     the held movement keys, like Java's selectCell(defaultCellListener) body;
//     isReady() still reports the port's ready flag.
//   * The actor loop is pumped from update() (Java runs Actor.process() on a
//     dedicated thread): bounded single-threaded steps while the hero has an
//     action in flight. Actor::init() seeds the scheduler from the live hero
//     and level on create().
//   * onBackPressed() keeps the shell fallback (return to the title scene)
//     instead of Java's WndGame because the existing playable-shell tests pin
//     that behaviour; WndGame is reachable through openGameWindow().
#pragma once

#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace ui {
class AttackIndicator;
class GameLog;
class StatusPane;
class Toolbar;
}  // namespace ui

namespace actors {
namespace sprites {
class HeroSprite;
}  // namespace sprites
}  // namespace actors

namespace tiles {
class DungeonTilemap;
class FogOfWar;
}  // namespace tiles

namespace scenes {

class GameScene : public PixelScene {
public:
	// Edge length in pixels of one placeholder tilemap cell. Java's
	// DungeonTilemap.SIZE is 16; the M1 placeholder is a compact 8 so the
	// whole level fits the 480x320 target.
	static constexpr int TILE_PX = 8;

	// Java: static GameScene scene; (:159). The single active instance, the
	// same "one scene" assumption PixelScene::uiCamera makes.
	inline static GameScene* scene = nullptr;

	// Java: public static boolean tagDisappeared = false; (:845). Tag clears
	// it on click; the Java update() sets it back when tags stop appearing.
	inline static bool tagDisappeared = false;

	// Java selects the scene with TitleScene.class. C++ has no reflection:
	// this factory builds a fresh GameScene for Game::SceneFactory.
	static spd::Ref<watabou::noosa::Scene> createScene();

	// The scene installed when create() finds no hero/level (Java's
	// switchNoFade(TitleScene.class)). nullptr means "stay on the empty
	// scene"; the caller owns the returned factory's lifetime.
	static void setFallbackSceneFactory(watabou::noosa::Game::SceneFactory factory);
	static watabou::noosa::Game::SceneFactory fallbackSceneFactory();

	// The ordered draw layers, back to front. Java has many more groups; M1
	// keeps exactly the ones the skeleton uses.
	spd::Ref<watabou::noosa::Group> terrain;
	spd::Ref<watabou::noosa::Group> heaps;
	spd::Ref<watabou::noosa::Group> mobs;
	spd::Ref<watabou::noosa::Group> effects;
	spd::Ref<watabou::noosa::Group> uiGroup;

	// Java: public static void show(Window wnd) (:1416-1438). The offset
	// inheritance from an inventory pane is not ported.
	static void show(const spd::Ref<ui::Window>& wnd);
	// Java: public static boolean showingWindow() (:1440-1448).
	static bool showingWindow();

	// Java call sites: Toolbar inventory button (WndBag), onBackPressed()
	// (WndGame) and WndGame's settings button (WndSettings). They are public
	// helpers here because the toolbar/menu click paths that call them are
	// still TODO in their own files. Each is a no-op (documented, never a
	// silent one: it is simply not called) when there is no active scene.
	static void openBagWindow();
	static void openGameWindow();
	static void openSettingsWindow();

	// Java: public static void selectCell( CellSelector.Listener listener )
	// (:1616-1625). Cancels a pending non-default selection (onSelect(null)),
	// installs the listener, enables the selector from the hero's ready flag
	// and records the listener's prompt text (the HUD prompt widget is UI).
	static void selectCell(const spd::Ref<CellSelector::Listener>& listener);

	// Java: scene.prompt(listener.prompt()) inside selectCell. The HUD prompt
	// widget is UI; the text is recorded on the active scene instead.
	static spd::String cellSelectorPrompt();

	// Java: public static void ready() (:1707-1716) -> selectCell(
	// defaultCellListener ). Resets the active scene's cell selector to the
	// default listener, clears held movement keys and sets the enabled flag;
	// also flips the ready flag that isReady() reports.
	static void ready();
	static bool isReady();

	// Java: static CellSelector cellSelector (:180). The active scene's
	// selector, or null when no GameScene is active.
	static spd::Ref<CellSelector> cellSelector();

	// Java: public static boolean cancelCellSelector() (:1627-1635). Cancels
	// a non-default selector (resetKeyHold + cancel) and reports whether one
	// was cancelled.
	static bool cancelCellSelector();

	// Java: public static void flash(int color) (:1524-1545). M1 visual
	// seam: records the colour and counts the request; no fade is added.
	static void flash(int col);

	// Java: public static void updateMap() / updateMap(int cell)
	// (:1373-1402). Marks the placeholder tilemap for a rebuild on the next
	// update(); the per-cell variant accepts Java's cell argument but the
	// placeholder rebuilds the whole map.
	static void updateMap();
	static void updateMap(int cell);

	// Java: public static void updateFog() (:1488-1493),
	// updateFog(int x, int y, int w, int h) (:1495-1500) and
	// updateFog(int cell, int radius) (:1502-1507). The fog layer is ported
	// (tiles::FogOfWar); Java's matching wallBlocking updates are a seam (the
	// occlusion atlas texture is not wired).
	static void updateFog();
	static void updateFog(int x, int y, int w, int h);
	static void updateFog(int cell, int radius);

	// Java: public static void afterObserve() (:1509-1523). Mob sprite
	// visibility is a sprite-layer seam (CharSprite is not ported).
	static void afterObserve();

	// Java: public static synchronized Emitter emitter() (:1258-1266) and
	// floorEmitter() (:1268-1276). Each recycles a dead Emitter of its own
	// kind or creates one, revives it and returns it.
	//
	// Java keeps two pooled Groups (emitters, floorEmitters). This port has
	// no separate groups: every emitter is a child of `effects`, the group
	// the M1 scene already owns. Recycling is a typed per-kind pool because
	// C++ has no RTTI for Group.recycle(Class); the semantics match -- a
	// dead emitter is revived in place, a fresh one is added to the group.
	// Returns nullptr when no GameScene is active, exactly like Java.
	static watabou::noosa::particles::Emitter* emitter();
	static watabou::noosa::particles::Emitter* floorEmitter();

	int flashCount() const;
	int lastFlashColor() const;

	// Port-only test accessor: the fog layer added in create() (Java's private
	// `fog` field, GameScene.java:170).
	spd::Ref<tiles::FogOfWar> fogLayer() const;

	// Java: public void create() (:221-779) / update() (:851-946) /
	// destroy() (:781-797) / onBackPressed() (:1032-1037).
	void create() override;
	void update() override;
	void destroy() override;

protected:
	void onBackPressed() override;

private:
	// Paints Level::map into the placeholder Bitmap (TILE_PX cells) and
	// installs/replaces the Image texture.
	void rebuildTilemap();
	void updateHeroMarker();
	void updateHud();

	inline static watabou::noosa::Game::SceneFactory fallbackSceneFactory_ =
	    nullptr;
	inline static bool ready_ = false;

	spd::Ref<watabou::noosa::Image> tilemap_;
	spd::Ref<watabou::noosa::ColorBlock> heroMarker_;
	spd::Ref<watabou::noosa::BitmapText> hudText_;

	// Java: private FogOfWar fog (:170).
	spd::Ref<tiles::FogOfWar> fog_;

	// Java: private static CellSelector cellSelector (:180) and the tiles it
	// wraps. The tilemap is hidden: the placeholder Image above is the visible
	// terrain, this one only feeds the selector's screen<->cell conversions.
	spd::Ref<CellSelector> cellSelector_;
	spd::Ref<tiles::DungeonTilemap> selectorMap_;
	// Java: private HeroSprite hero (:171). Kept for per-frame placement.
	spd::Ref<actors::sprites::HeroSprite> heroSprite_;

	// Real HUD panes (Java GameScene fields status/log/toolbar/attack).
	spd::Ref<ui::StatusPane> statusPane_;
	spd::Ref<ui::Toolbar> toolbar_;
	spd::Ref<ui::GameLog> gameLog_;
	spd::Ref<ui::AttackIndicator> attackIndicator_;

	// Per-scene recycling pools for emitter()/floorEmitter(). The effects
	// Group owns the emitters; these refs keep dead ones alive for reuse,
	// mirroring Java's two emitter Groups. Cleared with the scene.
	std::vector<spd::Ref<watabou::noosa::particles::Emitter>> emitterPool_;
	std::vector<spd::Ref<watabou::noosa::particles::Emitter>> floorEmitterPool_;

	bool mapDirty_ = true;
	int flashCount_ = 0;
	int lastFlashColor_ = 0;

	// Java: scene.prompt(...) installs the targeting prompt on the HUD. The
	// HUD prompt widget is UI; the last prompt text is kept here instead.
	// Last member: adding it changes no earlier field offset.
	spd::String prompt_;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
