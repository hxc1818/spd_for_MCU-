// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   GameScene.java
//
// WHAT THIS IS
//   The in-game screen: the ordered scene groups (terrain, heaps, mobs,
//   effects, ui), the real terrain tilemap stack (DungeonTerrainTilemap,
//   WallOcclusionTilemap, TerrainFeaturesTilemap, RaisedTerrainTilemap,
//   DungeonWallsTilemap, WallBlockingTilemap), the FogOfWar layer, a hero
//   marker, the real HUD panes (StatusPane, Toolbar, GameLog,
//   AttackIndicator, and the InventoryPane at interface size 2), the modal
//   Window helpers (WndBag/WndGame/WndSettings open helpers included), and
//   the scene lifecycle (create/update/destroy/onBackPressed).
//
// PORT NOTES
//   * Java bails out through TitleScene.class. The fallback is a factory
//     seam (setFallbackSceneFactory) with no dependency on a concrete scene.
//   * The world unit is TILE_PX px per dungeon cell (16, the same geometry
//     every sprite, effect and DungeonTilemap helper already uses). The
//     tilemaps are built at DungeonTilemap::SIZE and scaled by TILE_PX / SIZE
//     when they join the scene, so the two stay in step if the world scale
//     ever changes again. Java is always at 16.
//   * The terrain group holds the real layers in Java's relative paint order
//     (terrain, visual grid, occlusion, features, raised terrain, walls, wall
//     blocking).
//     Java adds the raised/walls/wall-blocking layers directly to the scene
//     above the mobs group; the port keeps them inside the terrain group so
//     the top-level group indices pinned by tests/scenes/test_game_scene.cpp
//     stay valid (documented deviation).
//   * The CellSelector wraps the real DungeonTerrainTilemap, like Java
//     (:380). DungeonTilemap::screenToTile divides by the drawn cell size,
//     which is SIZE * scale, so pointer selection lands on the rendered cell.
//   * updateFog() drives both FogOfWar and WallBlockingTilemap, like Java's
//     (:1488-1507) three overloads.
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
//   * onBackPressed() cancels a pending action/selection first (Java's
//     cancel()), but keeps the shell fallback (return to the title scene)
//     instead of Java's WndGame because the existing playable-shell tests pin
//     that behaviour; WndGame is reachable through openGameWindow() and the
//     menu pane's BACK button.
//   * BACK-key listener order. KeyEvent is a stack-mode Signal: the most
//     recently added listener is dispatched first and may consume the event.
//     Scene::create() registers the scene's own listener before anything else,
//     so it runs last; HUD buttons register as they are constructed; a Window
//     registers when it is shown. The MenuPane is created during create() --
//     in the port after the CellSelector, matching Java's CellSelector (:380)
//     before MenuPane (:447) -- so with a window open the order is
//     Window > MenuPane > CellSelector > ... > Scene: the window consumes BACK
//     first, then the menu's BACK button (WndGame), then the scene fallback.
//     Never create the menu lazily: a listener added after a window would run
//     in front of it and steal its BACK.
//   * The MenuPane lives in the ui HUD group (the port's HUD container) rather
//     than directly on the scene like Java's add(menu); it keeps uiCamera as
//     its camera either way.
#pragma once

#include <optional>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/SkinnedBlock.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace ui {
class ActionIndicator;
class AttackIndicator;
class Banner;
class BossHealthBar;
class CharHealthIndicator;
class GameLog;
class InventoryPane;
class LootIndicator;
class MenuPane;
class ResumeIndicator;
class StatusPane;
class StyledButton;
class TargetHealthIndicator;
class Toast;
class Toolbar;
}  // namespace ui

namespace actors {
class Char;
namespace blobs {
class Blob;
}  // namespace blobs
namespace mobs {
class Mob;
}  // namespace mobs
namespace sprites {
class CharSprite;
class HeroSprite;
}  // namespace sprites
}  // namespace actors

namespace effects {
class CheckedCell;
class FloatingText;
class Ripple;
class SpellSprite;
class TargetedCell;
}  // namespace effects

namespace items {
class Heap;
class Item;
}  // namespace items

namespace tiles {
class DungeonTerrainTilemap;
class DungeonTilemap;
class DungeonWallsTilemap;
class FogOfWar;
class GridTileMap;
class RaisedTerrainTilemap;
class TerrainFeaturesTilemap;
class WallBlockingTilemap;
class WallOcclusionTilemap;
}  // namespace tiles

namespace levels {
class Level;
}  // namespace levels

namespace scenes {

class GameScene : public PixelScene {
public:
	// Edge length in pixels of one dungeon cell in the port's world. It is
	// DungeonTilemap::SIZE (16): the tilemaps, sprites, effects and the
	// DungeonTilemap conversion helpers all share that geometry, so nothing
	// needs rescaling (a static_assert in the .cpp keeps the two equal).
	static constexpr int TILE_PX = 16;

	// Port cap on each emitter pool (emitters and floorEmitters). Java's
	// Group.recycle grows without bound; the MCU port keeps the pool's memory
	// bounded and hands out nullptr once the cap is reached (every Java caller
	// already null-checks emitter()). Dead emitters are always reused first.
	static constexpr int MAX_EMITTERS = 64;

	// Java: static GameScene scene; (:159). The single active instance, the
	// same "one scene" assumption PixelScene::uiCamera makes.
	inline static GameScene* scene = nullptr;

	// Java: public static boolean updateItemDisplays = false; (:843). Set by
	// Item::updateQuickslot(); update() consumes it before the hero guard and
	// refreshes the quickslot bar, the inventory pane (and the action tag when
	// it shows a MeleeWeapon.Charger), exactly like Java.
	inline static bool updateItemDisplays = false;

	// Java: public static boolean tagDisappeared = false; (:845). Tag clears
	// it on click; the Java update() sets it back when tags stop appearing.
	inline static bool tagDisappeared = false;

	// Java: public static boolean updateTags = false; (:846). Forces the tag
	// strip to re-read every indicator state on the next update().
	inline static bool updateTags = false;

	// Java: private static boolean invVisible = true; (:206) -- survives scene
	// swaps so the inventory pane keeps its last shown/hidden state.
	inline static bool invVisible = true;
	// Java: private static Point lastOffset = null; (:948). Set when a window
	// closes (Java's erase() override) or by centerNextWndOnInvPane()/
	// nextWndOffset(); cleared at the start of every update().
	inline static std::optional<watabou::utils::Point> lastOffset;

	// Java selects the scene with TitleScene.class. C++ has no reflection:
	// this factory builds a fresh GameScene for Game::SceneFactory.
	static spd::Ref<watabou::noosa::Scene> createScene();

	// The scene installed when create() finds no hero/level (Java's
	// switchNoFade(TitleScene.class)). nullptr means "stay on the empty
	// scene"; the caller owns the returned factory's lifetime.
	static void setFallbackSceneFactory(watabou::noosa::Game::SceneFactory factory);
	static watabou::noosa::Game::SceneFactory fallbackSceneFactory();

	// The ordered draw layers, back to front. Java has many more groups; the
	// port keeps the ones the scene uses. The first six indices are pinned by
	// tests/scenes/test_game_scene.cpp, so every group added later is appended
	// at the end (the same policy emoicons followed).
	spd::Ref<watabou::noosa::Group> terrain;
	spd::Ref<watabou::noosa::Group> heaps;
	spd::Ref<watabou::noosa::Group> mobs;
	spd::Ref<watabou::noosa::Group> effects;
	spd::Ref<watabou::noosa::Group> uiGroup;

	// Java: private Group ripples; (:188) -- a child of terrain, drawn with the
	// water layer. GameScene::ripple() recycles from it.
	spd::Ref<watabou::noosa::Group> ripples;
	// Java: private Group gases; (:196) -- the BlobEmitter layer.
	spd::Ref<watabou::noosa::Group> gases;
	// Java: private Group statuses; (:198) -- the FloatingText pool behind
	// GameScene::status().
	spd::Ref<watabou::noosa::Group> statuses;
	// Java: private Group healthIndicators; (:202) -- CharHealthIndicator bars.
	spd::Ref<watabou::noosa::Group> healthIndicators;
	// Java: private Group emoicons; (:199). Appended after the ui group by the
	// port to keep the pinned group order of the earlier scene tests.
	spd::Ref<watabou::noosa::Group> emoicons;
	// Java: private Group spells; (:197) -- the SpellSprite pool behind
	// spellSprite(). Appended after healthIndicators for the same reason.
	spd::Ref<watabou::noosa::Group> spells;
	// Java: private Group checkedCells; (:201) -- the CheckedCell pool
	// behind checkedCell().
	spd::Ref<watabou::noosa::Group> checkedCells;
	// Java: private Group targetedCells; (:202) -- the TargetedCell pool
	// behind targetedCell(). Appended after spells so the earlier pinned group
	// indices stay valid (the same policy emoicons followed).
	spd::Ref<watabou::noosa::Group> targetedCells;

	// Java: public static void show(Window wnd) (:1416-1438): cancel first,
	// then inherit the offset of a window that was just erased (lastOffset) or
	// of an open one while the inventory pane is visible.
	static void show(const spd::Ref<ui::Window>& wnd);
	// Java: public static boolean showingWindow() (:1440-1448).
	static bool showingWindow();

	// Java: public static boolean cancel() (:1692-1705). Resets the held
	// movement keys; a pending hero action or rest is cleared (true), else
	// the pending cell selection is cancelled (cancelCellSelector()).
	static bool cancel();

	// Java: public static void toggleInvPane() (:1462-1473). Shows/hides the
	// inventory pane and repositions the toolbar over or below it.
	static void toggleInvPane();

	// Java: public static void layoutTags() (:964-1030). Stacks the
	// attack/loot/action/resume tags along the HUD edge (the left or right
	// side per SPDSettings::flipTags), flips each one to the edge it is on and
	// shrinks the game log to the remaining width.
	static void layoutTags();

	// Java: public static void centerNextWndOnInvPane() (:1475-1480) and
	// nextWndOffset( Point ofs ) (:1482-1486): record where the next window
	// should open. show() consumes the recorded offset.
	static void centerNextWndOnInvPane();
	static void nextWndOffset(const watabou::utils::Point& ofs);

	// Java: public static void handleCell( int cell ) (:1612-1614) -- feed a
	// cell to the selector as a left-click selection.
	static void handleCell(int cell);

	// Java: public static WndBag selectItem( WndBag.ItemSelector listener )
	// (:1637-1653): the inventory pane takes the selector when it is open,
	// otherwise a WndBag window is shown. Returns null in the pane case.
	static spd::Ref<windows::WndBag> selectItem(
	    const spd::Ref<windows::WndBag::ItemSelector>& listener);

	// Java: public static void examineCell( Integer cell ) (:1726-1754). A
	// null/out-of-range/unseen cell is ignored; otherwise the objects on the
	// cell are examined (one -> directly, many -> WndOptions). The
	// RightClickMenu branch of defaultCellListener mirrors it.
	static void examineCell(std::optional<int32_t> cell);

	// Java: public static void pickUp( Item item, int pos ) (:1282-1284):
	// hand a picked-up item to the toolbar's flying-item animation. A no-op
	// with no active scene, like Java.
	static void pickUp(const spd::Ref<items::Item>& item, int cell);

	// Java: public static void pickUpJournal( Item item, int pos )
	// (:1286-1288): hand a picked-up journal item to the menu pane's
	// picked-up indicator. A no-op with no active scene, like Java.
	static void pickUpJournal(const spd::Ref<items::Item>& item, int cell);

	// Java: public static void flashForDocument( Document doc, String page )
	// (:1290-1304): a hint in the game log (guidebook pages), a status flash
	// over the hero and the menu pane's blinking journal button for the page.
	static void flashForDocument(journal::Document::Type doc,
	                             const std::string& page);

	// Java: public static void updateKeyDisplay() (:1348-1350): refresh the
	// menu pane's journal-button key display after keys change.
	static void updateKeyDisplay();

	// Java: public static void updateAvatar() (:1356-1358): refresh the
	// status pane's class avatar (HeroDisguise swaps it). A no-op with no
	// active scene; HeroDisguise::fx is the Java call site.
	static void updateAvatar();

	// Java call sites: the inventory window (WndBag), onBackPressed()
	// (WndGame) and WndGame's settings button (WndSettings). The Toolbar now
	// drives the first through show()/selectItem() like Java; these helpers
	// stay for the shell and windows. Each is a no-op (documented, never a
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

	// Java: public static void endIntro() (:1306-1346): finish the tutorial
	// intro -- fade the HUD back in over 2s, print the tutorial log line and
	// reveal the floor-1 secret doors. Called from MenuPane's story window.
	static void endIntro();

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

	// Java: public static void gameOver() (:1547-1600): show the GAME_OVER
	// banner and the restart/menu buttons on the active scene. The run's save
	// is deleted by Hero::reallyDie (Dungeon::deleteGame), exactly like Java;
	// the ranking record is submitted by Dungeon::fail on the killing blow.
	// SEAM: Hero::reallyDie (actors/hero/Hero.cpp, another lane) still has to
	// call this from its render-thread callback; the port runs such callbacks
	// synchronously, so a plain call at that site is enough.
	static void gameOver();
	// Java: public static void bossSlain() (:1602-1610): show BOSS_SLAIN
	// banner and play Assets.Sounds.BOSS when the hero is alive.
	static void bossSlain();

	// Port-only test accessors for the game-over overlay (Java keeps the
	// banner and both buttons as locals of gameOver()).
	bool gameOverShown() const;
	spd::Ref<ui::Banner> gameOverBanner() const;
	spd::Ref<ui::StyledButton> gameOverRestartButton() const;
	spd::Ref<ui::StyledButton> gameOverMenuButton() const;

	// Java: public static void updateMap() / updateMap(int cell)
	// (:1373-1402). Re-syncs every terrain layer from Dungeon.level.map (the
	// port's tilemaps hold a copy; Java's map[] is the level array) and marks
	// it for a full or per-cell redraw, then updates the fog like Java.
	static void updateMap();
	static void updateMap(int cell);

	// Java: public static void plantSeed( int cell ) (:1404-1408): grow the
	// plant at `cell` on the features layer (a no-op with no active scene).
	static void plantSeed(int cell);

	// Java: public static void updateFog() (:1488-1493),
	// updateFog(int x, int y, int w, int h) (:1495-1500) and
	// updateFog(int cell, int radius) (:1502-1507). The fog layer is the real
	// tiles::FogOfWar; each overload also drives the real
	// tiles::WallBlockingTilemap exactly like Java.
	static void updateFog();
	static void updateFog(int x, int y, int w, int h);
	static void updateFog(int cell, int radius);

	// Java: public static void afterObserve() (:1509-1523). Updates the
	// visibility of every mob sprite from heroFOV; the Ghoul life-link
	// visibility is still a mob seam.
	static void afterObserve();

	// Java: public static void effect( Visual effect ) (:1204-1206) -- adds a
	// gizmo to the effects group (the scene's own layer).
	static void effect(const spd::Ref<watabou::noosa::Gizmo>& effect);

	// Java: GameScene.add( EmoIcon icon ) (:1187-1189) -- the emoicon group.
	static void emoIcon(const spd::Ref<watabou::noosa::Gizmo>& icon);

	// The inherited Group::add stays visible next to the static overloads
	// below (C++ name hiding would otherwise shadow it inside this class).
	using watabou::noosa::Group::add;

	// Java: public static void add( Blob gas ) (:1147-1152) -- schedule the
	// blob and attach its BlobEmitter to the gases group.
	static void add(const spd::Ref<actors::blobs::Blob>& gas);
	// Java: public static void add( Heap heap ) (:1154-1160) -- mark it
	// explored and add/recycle its ItemSprite in the heaps group.
	static void add(const spd::Ref<items::Heap>& heap);
	// Java: public static void discard( Heap heap ) (:1162-1166) -- hand a
	// removed heap's sprite to the heaps group as a DiscardedItemSprite.
	static void discard(const spd::Ref<items::Heap>& heap);
	// Java: public static void add( Mob mob ) (:1168-1170) and
	// add( Mob mob, float delay ) (:1176-1185) -- add to the level, sprite the
	// mob and schedule it a whole turn out when the scene is live.
	static void add(const spd::Ref<actors::mobs::Mob>& mob);
	static void add(const spd::Ref<actors::mobs::Mob>& mob, float delay);
	// Java: public static void addSprite( Mob mob ) (:1172-1174) -- give a mob
	// its scene sprite without adding it to the level or the scheduler. The
	// Ghoul life link uses it for a downed Ghoul that has left both. Java
	// dereferences `scene` unconditionally; the port reproduces that NPE.
	static void addSprite(const spd::Ref<actors::mobs::Mob>& mob);
	// Java: public static void add( CharHealthIndicator indicator )
	// (:1191-1193) -- the healthIndicators group.
	static void add(const spd::Ref<ui::CharHealthIndicator>& indicator);

	// Java: public static Ripple ripple( int pos ) (:1244-1250) -- recycle a
	// Ripple from the ripples group; null without a scene.
	static effects::Ripple* ripple(int pos);

	// Java: public static CheckedCell checkedCell( int pos, int source )
	// (:1212-1220) -- recycle a CheckedCell from the checkedCells group; null
	// without a scene.
	static effects::CheckedCell* checkedCell(int pos, int source);

	// Java: public static TargetedCell targetedCell( int pos, int color,
	// float delay ) (:1222-1224) and targetedCell( int pos, float delay )
	// (:1226-1242) -- recycle the reticle for `pos` from the targetedCells
	// group (or reuse the live one already indexed in TargetedCell::cells) and
	// arm it for Actor.now() + delay. The color overload is Java's, which
	// ignores the color. Returns the non-owning pointer (the group owns it),
	// or null without a scene, exactly like ripple().
	static effects::TargetedCell* targetedCell(int pos, int color, float delay);
	static effects::TargetedCell* targetedCell(int pos, float delay);

	// Java: public static void sortMobSprites() (:1086-1104) -- the public
	// static entry point. The port's work happens on the active scene's mobs
	// group; Pushing::Effect is the first caller outside the scene. Returning
	// void and no-oping without a scene matches Java's `if (scene != null)`.
	// (Java's method is public static; the port's instance half is
	// sortMobSpritesInScene() below.)
	static void sortMobSprites();

	// Java: public static FloatingText status() (:1278-1280) -- recycle a
	// FloatingText from the statuses group; null without a scene. Also the
	// provider CharSprite::showStatus installs through FloatingText.
	static spd::Ref<effects::FloatingText> status();

	// Java: public static synchronized SpellSprite spellSprite()
	// (:1254-1256) -- recycle a SpellSprite from the spells group; null
	// without a scene (Java NPEs there).
	static spd::Ref<effects::SpellSprite> spellSprite();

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

	// Port-only test accessors for the terrain stack (Java's private
	// tiles/terrainFeatures/walls fields, :162-166, and the raised/occlusion/
	// wallBlocking fields at :164-168, plus the visualGrid field at :163).
	tiles::DungeonTerrainTilemap* terrainTilemap() const;
	tiles::GridTileMap* visualGridTilemap() const;
	tiles::DungeonWallsTilemap* wallsTilemap() const;
	tiles::TerrainFeaturesTilemap* terrainFeaturesTilemap() const;
	tiles::RaisedTerrainTilemap* raisedTerrainTilemap() const;
	tiles::WallOcclusionTilemap* occlusionTilemap() const;
	tiles::WallBlockingTilemap* wallBlockingTilemap() const;

	// Port-only test accessor: the inventory pane (Java's private `inventory`
	// field, :205); null unless the interface size is 2.
	ui::InventoryPane* inventoryPane() const;

	// Port-only test accessor: the HUD menu pane (Java's private `menu`
	// field, :173).
	ui::MenuPane* menuPane() const;

	// Port-only test accessors for the sprite layer: the tracked mob sprite
	// for a char (null when none), how many mob sprites are tracked, and the
	// hero sprite. Char::sprite also points at these now; the accessors keep
	// the scene-owned iteration observable.
	actors::sprites::CharSprite* charSprite(actors::Char* ch) const;
	int mobSpriteCount() const;
	actors::sprites::HeroSprite* heroSprite() const;

	// Port-only test accessors for the HUD strip: the four tags and the
	// toolbar (Java keeps all of them private).
	ui::AttackIndicator* attackTag() const;
	ui::LootIndicator* lootTag() const;
	ui::ActionIndicator* actionTag() const;
	ui::ResumeIndicator* resumeTag() const;
	ui::Toolbar* toolbar() const;

	// Java: public void create() (:221-779) / update() (:851-946) /
	// destroy() (:781-797) / onBackPressed() (:1032-1037).
	void create() override;
	void update() override;
	void destroy() override;

	// Java: @Override public synchronized void onPause() (:822-831): wait for
	// the actor thread, then quicksave (Dungeon.saveAll + Badges/Journal
	// globals). The port is single-threaded, so the wait collapses to nothing.
	void onPause() override;

protected:
	void onBackPressed() override;

private:
	// Re-copies Level::map into every terrain layer and marks it for a full
	// redraw (Java's tilemaps share the level array by reference; the port's
	// DungeonTilemap owns a copy, see DungeonTilemap::syncMapFromLevel).
	void remapTilemaps();
	// The per-cell variant: re-copy, then update the 3x3 neighbourhood of
	// `cell` exactly like DungeonTilemap::updateMapCell.
	void remapTilemapCell(int cell);
	void updateHeroMarker();
	void updateHud();

	// Java addMobSprite (:1077-1083) / sortMobSprites (:1086-1104), split into
	// a reconcile pass (add new, drop dead/departed) and a placement pass.
	// keepWhenAbsent is the port-only pin addSprite(Mob) sets (see
	// MobSpriteEntry).
	void addMobSprite(const spd::Ref<actors::mobs::Mob>& mob,
	                  bool keepWhenAbsent = false);
	void syncMobSprites();
	void updateMobSprites();
	// The instance half of Java's static sortMobSprites(); the public static
	// wrapper above dispatches here for the active scene.
	void sortMobSpritesInScene();
	void clearMobSprites();
	// Java: private void showBanner( Banner banner ) (:1135-1143) -- centre it
	// on the UI camera above the hero and put it in front.
	void showBanner(const spd::Ref<ui::Banner>& banner);
	// Java: private void addHeapSprite( Heap heap ) (:1057-1062),
	// private void addDiscardedSprite( Heap heap ) (:1064-1069) and
	// private void addBlobSprite( Blob gas ) (:1071-1075).
	void addHeapSprite(const spd::Ref<items::Heap>& heap);
	void addDiscardedSprite(const spd::Ref<items::Heap>& heap);
	void addBlobSprite(const spd::Ref<actors::blobs::Blob>& gas);

	inline static watabou::noosa::Game::SceneFactory fallbackSceneFactory_ =
	    nullptr;
	inline static bool ready_ = false;

	spd::Ref<watabou::noosa::ColorBlock> heroMarker_;
	spd::Ref<watabou::noosa::BitmapText> hudText_;

	spd::Ref<watabou::noosa::SkinnedBlock> water_;
	float waterOfs_ = 0.0f;

	// Java: private DungeonTerrainTilemap tiles (:162); private
	// TerrainFeaturesTilemap terrainFeatures (:165); private
	// DungeonWallsTilemap walls (:166); private WallOcclusionTilemap
	// occlusion (:164); private RaisedTerrainTilemap raisedTerrain (:166);
	// private WallBlockingTilemap wallBlocking (:168); private GridTileMap
	// visualGrid (:163). The terrain layer's static instance backs
	// DungeonTerrainTilemap::tile() (WndInfoCell).
	// All seven live in the port's terrain group (see the header note).
	spd::Ref<tiles::DungeonTerrainTilemap> terrainTilemap_;
	spd::Ref<tiles::GridTileMap> visualGrid_;
	spd::Ref<tiles::WallOcclusionTilemap> occlusion_;
	spd::Ref<tiles::TerrainFeaturesTilemap> terrainFeatures_;
	spd::Ref<tiles::RaisedTerrainTilemap> raisedTerrain_;
	spd::Ref<tiles::DungeonWallsTilemap> wallsTilemap_;
	spd::Ref<tiles::WallBlockingTilemap> wallBlocking_;
	std::vector<spd::Ref<watabou::noosa::Tilemap>> customTileVisuals_;

	// Java: private FogOfWar fog (:170).
	spd::Ref<tiles::FogOfWar> fog_;

	// Java: private static CellSelector cellSelector (:180), wrapping the real
	// terrain tilemap like Java's `new CellSelector( tiles )`.
	spd::Ref<CellSelector> cellSelector_;
	// Java: private HeroSprite hero (:171). Kept for per-frame placement.
	spd::Ref<actors::sprites::HeroSprite> heroSprite_;

	// Java: every Mob owns its sprite through the Char.sprite back-reference.
	// The list stays as the scene's iteration order for afterObserve()/
	// placement; the mobs Group is the sprite's owner. The Mob Ref keeps the
	// key alive while tracked; a dying sprite is handed to the mobs Group and
	// erased from this list.
	struct MobSpriteEntry {
		spd::Ref<actors::mobs::Mob> mob;
		spd::Ref<actors::sprites::CharSprite> sprite;
		// Port-only. True for sprites added by addSprite(Mob): Java's
		// addMobSprite has no level-membership check, so a downed Ghoul's
		// sprite stays while the Ghoul is out of level.mobs but alive
		// (beingLifeLinked). The port's polling reconcile below must not
		// undo addSprite; the pin clears once the mob is back on the level.
		bool keepWhenAbsent = false;
	};
	std::vector<MobSpriteEntry> mobSprites_;

	// The level the tracked sprites were built for: a level swap clears and
	// rebuilds them (Java recreates the whole GameScene instead).
	spd::Ref<levels::Level> spriteLevel_;

	// Real HUD panes (Java GameScene fields status/log/toolbar/attack).
	spd::Ref<ui::StatusPane> statusPane_;
	spd::Ref<ui::BossHealthBar> bossHealthBar_;
	spd::Ref<ui::Toolbar> toolbar_;
	spd::Ref<ui::GameLog> gameLog_;
	spd::Ref<ui::AttackIndicator> attackIndicator_;
	// Java: private LootIndicator loot; private ActionIndicator action;
	// private ResumeIndicator resume; (:212-214) -- the other three tags.
	spd::Ref<ui::LootIndicator> lootIndicator_;
	spd::Ref<ui::ActionIndicator> actionIndicator_;
	spd::Ref<ui::ResumeIndicator> resumeIndicator_;

	// Java: private boolean tagAttack/tagLoot/tagAction/tagResume (:959-962):
	// the indicator states the last tag layout was computed from.
	bool tagAttack_ = false;
	bool tagLoot_ = false;
	bool tagAction_ = false;
	bool tagResume_ = false;

	// Java: private InventoryPane inventory; (:205) -- only created when the
	// interface size is 2 (full desktop UI).
	spd::Ref<ui::InventoryPane> inventory;

	// Java: private MenuPane menu; (:173). Created during create() (see the
	// BACK-key listener order in the header) so a Window shown later always
	// sits in front of it on the KeyEvent signal.
	spd::Ref<ui::MenuPane> menu;

	// Java: add( new TargetHealthIndicator() ) (:376) -- the wide HP bar over
	// the targeted char. Its constructor installs the static
	// TargetHealthIndicator::instance QuickSlotButton targets; the raw pointer
	// here is only the identity destroy() uses to unregister it (the scene's
	// member list owns the object).
	ui::TargetHealthIndicator* targetHealthIndicator_ = nullptr;

	// Per-scene recycling pools for emitter()/floorEmitter(). The effects
	// Group owns the emitters; these refs keep dead ones alive for reuse,
	// mirroring Java's two emitter Groups. Cleared with the scene.
	std::vector<spd::Ref<watabou::noosa::particles::Emitter>> emitterPool_;
	std::vector<spd::Ref<watabou::noosa::particles::Emitter>> floorEmitterPool_;

	int flashCount_ = 0;
	int lastFlashColor_ = 0;

	// Port addition: the game-over overlay's pieces (Java keeps them as
	// locals of the static gameOver()) and the shown flag the tests read.
	bool gameOverShown_ = false;
	spd::Ref<ui::Banner> gameOverBanner_;
	spd::Ref<ui::StyledButton> gameOverRestart_;
	spd::Ref<ui::StyledButton> gameOverMenu_;

	// Java: scene.prompt(...) installs the targeting prompt on the HUD. The
	// HUD prompt widget is UI; the last prompt text is kept here instead.
	// Last member: adding it changes no earlier field offset.
	void showPromptToast(const std::string& text);
	spd::String prompt_;
	spd::Ref<ui::Toast> promptToast_;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
