// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene (SPN v4.0.3),
// implementation. GameScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GameLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

// Placeholder tile palette. The real tile sheet is not ported; these are
// distinguishable opaque colours for the ids GameScene uses. There is no
// Terrain::FLOOR in SPD 4.0.3: plain floor is Terrain::EMPTY.
uint32_t terrainColor(int tile) {
	switch (tile) {
	case levels::Terrain::WALL:
		return 0xFF3A3A4Au;
	case levels::Terrain::EMPTY:
		return 0xFF9A9A8Au;
	case levels::Terrain::WATER:
		return 0xFF2E5CB8u;
	case levels::Terrain::GRASS:
		return 0xFF3FA34Du;
	case levels::Terrain::DOOR:
		return 0xFF8B5A2Bu;
	case levels::Terrain::OPEN_DOOR:
		return 0xFFC9A227u;
	case levels::Terrain::ENTRANCE:
		return 0xFF33D6D6u;
	case levels::Terrain::EXIT:
		return 0xFFE0562Eu;
	case levels::Terrain::CHASM:
		return 0xFF101010u;
	default:
		return 0xFF777777u;
	}
}

// Bright yellow, fully opaque: the hero placeholder marker.
constexpr int kHeroMarkerColor = static_cast<int>(0xFFFFFF00u);

// Java's Group.recycle(Emitter.class) + revive(). The port's Group.recycle()
// cannot filter by type without RTTI, so each emitter kind keeps its own pool:
// revive the first dead one, or create a fresh emitter and attach it to the
// group in Java's order (the pool only holds an extra reference).
watabou::noosa::particles::Emitter* acquireEmitter(
    std::vector<spd::Ref<watabou::noosa::particles::Emitter>>& pool,
    const spd::Ref<watabou::noosa::Group>& group) {
	if (group == nullptr) {
		return nullptr;
	}
	for (auto& candidate : pool) {
		if (candidate != nullptr && !candidate->exists) {
			candidate->revive();
			return candidate.get();
		}
	}
	auto emitter = spd::makeRef<watabou::noosa::particles::Emitter>();
	group->add(emitter);
	pool.push_back(emitter);
	return emitter.get();
}

// CellSelector's target. Java wraps the real DungeonTerrainTilemap; the port's
// visible terrain is the placeholder Image, so this map only mirrors Level::map
// with one visual and is added hidden. Its 16px cells do not coincide with the
// placeholder's 8px rendering, so pointer selection can land on a neighbouring
// cell -- SEAM(Wave 38 D): a real DungeonTerrainTilemap renderer makes the two
// agree. Movement keys never go through this conversion.
class PlaceholderTilemap : public tiles::DungeonTilemap {
public:
	explicit PlaceholderTilemap(const spd::Ref<watabou::noosa::Texture>& tex)
	    : tiles::DungeonTilemap(tex) {}

protected:
	int getTileVisual(int pos, int tile, bool flat) override {
		(void)pos;
		(void)tile;
		(void)flat;
		return 0;
	}
};

// Java: GameScene.defaultCellListener (:1818-...). onSelect hands the picked
// cell to Hero::handle and schedules the hero's turn; onRightClick (the cell
// examine window) is UI and keeps Listener's no-op.
class DefaultCellListener : public CellSelector::Listener {
public:
	void onSelect(std::optional<int32_t> cell) override {
		// Java passes null on cancel; handle(int) would unbox it to an NPE.
		if (!cell.has_value()) return;
		if (Dungeon::hero == nullptr) return;
		if (Dungeon::hero->handle(*cell)) {
			Dungeon::hero->next();
		}
	}

	std::string prompt() override { return std::string(); }
};

spd::Ref<CellSelector::Listener>& defaultCellListener() {
	static spd::Ref<CellSelector::Listener> listener =
	    spd::makeRef<DefaultCellListener>();
	return listener;
}

// Actor::setHeroAliveCheck seam: Actor.process() keeps the turn going only
// while the hero is alive (Java reads Dungeon.hero directly, Actor.java:315).
bool heroAlive() {
	return Dungeon::hero != nullptr && Dungeon::hero->isAlive();
}

// Level::setGameSceneCheck seam: Java's `Dungeon.level != null && Game.scene()
// instanceof GameScene` (Level.java:1050, pressCell) and the `scene != null`
// guard of GameScene.add(Heap) (GameScene.java:1154-1159, autoExplored). The
// live GameScene only exists for the current level, so the two pointers are
// the whole predicate. Installed while this scene is active, cleared on
// destroy.
bool gameSceneExists() {
	return GameScene::scene != nullptr && Dungeon::level != nullptr;
}

// Upper bound on actor steps per frame. Java's actor thread runs until the
// hero parks; one frame here must stay bounded even if an actor keeps
// returning true without spending time.
constexpr int kMaxActorStepsPerFrame = 256;

}  // namespace

spd::Ref<watabou::noosa::Scene> GameScene::createScene() {
	return spd::makeRef<GameScene>();
}

void GameScene::setFallbackSceneFactory(
    watabou::noosa::Game::SceneFactory factory) {
	fallbackSceneFactory_ = factory;
}

watabou::noosa::Game::SceneFactory GameScene::fallbackSceneFactory() {
	return fallbackSceneFactory_;
}

void GameScene::show(const spd::Ref<ui::Window>& wnd) {
	if (scene != nullptr) {
		scene->addToFront(wnd);
	}
}

bool GameScene::showingWindow() {
	if (scene == nullptr) {
		return false;
	}
	// Java: for (Gizmo g : scene.members) if (g instanceof Window) return true.
	// With RTTI disabled the Window registry answers the instanceof question.
	for (int i = 0; i < scene->length; ++i) {
		const spd::Ref<watabou::noosa::Gizmo> member = scene->get(i);
		if (ui::Window::isWindow(member.get())) {
			return true;
		}
	}
	return false;
}

// Java: GameScene.show( new WndBag( Dungeon.hero.belongings.backpack, ...) ) at
// the Toolbar inventory call site. The item selector is optional there; the
// plain backpack window is the representable core.
void GameScene::openBagWindow() {
	if (scene == nullptr || Dungeon::hero == nullptr) {
		return;
	}
	show(spd::makeRef<windows::WndBag>(&Dungeon::hero->belongings.backpack));
}

// Java: onBackPressed() -> add( new WndGame() ) (and GameScene.show from the
// menu key). Kept as a helper because the BACK key keeps the shell fallback.
void GameScene::openGameWindow() {
	if (scene == nullptr) {
		return;
	}
	show(spd::makeRef<windows::WndGame>());
}

// Java: WndGame's settings button -> add( new WndSettings() ).
void GameScene::openSettingsWindow() {
	if (scene == nullptr) {
		return;
	}
	show(spd::makeRef<windows::WndSettings>());
}

// Java (:1616-1625): cancel the pending listener, install the new one, sync
// the enabled flag and show its prompt. The prompt HUD widget is UI, so its
// text is recorded on the scene (prompt_) instead.
void GameScene::selectCell(const spd::Ref<CellSelector::Listener>& listener) {
	const spd::Ref<CellSelector> selector = cellSelector();
	if (selector == nullptr) {
		// Java's static selector exists once any GameScene was created; the
		// port's lives in the scene, so there is nothing to retarget without
		// one. Headless callers simply get no selector.
		return;
	}
	if (selector->listener != nullptr &&
	    selector->listener != defaultCellListener()) {
		selector->listener->onSelect(std::nullopt);
	}
	// Java assigns the argument as-is (it is never null from ready()); the
	// port falls back to the default so a null argument can never leave the
	// selector unusable.
	selector->listener = listener != nullptr ? listener
	                                         : defaultCellListener();
	if (Dungeon::hero != nullptr) {
		selector->enabled = Dungeon::hero->ready_;
	}
	if (scene != nullptr && selector->listener != nullptr) {
		scene->prompt_ = spd::String(selector->listener->prompt());
	}
}

spd::String GameScene::cellSelectorPrompt() {
	if (scene == nullptr) {
		return spd::String();
	}
	return scene->prompt_;
}

// Java (:1707-1716) -> selectCell( defaultCellListener ): hand a pending
// custom selection its cancel callback and restore the default listener.
// The port also clears the held movement keys here (the pre-Wave-40 behaviour;
// Java clears them from CellSelector's cancel paths).
void GameScene::ready() {
	selectCell(defaultCellListener());
	if (scene != nullptr && scene->cellSelector_ != nullptr) {
		scene->cellSelector_->resetKeyHold();
	}
	ready_ = true;
}

bool GameScene::isReady() {
	return ready_;
}

spd::Ref<CellSelector> GameScene::cellSelector() {
	if (scene == nullptr) {
		return nullptr;
	}
	return scene->cellSelector_;
}

// Java: public static boolean cancelCellSelector() (:1627-1635).
bool GameScene::cancelCellSelector() {
	if (scene == nullptr || scene->cellSelector_ == nullptr) {
		return false;
	}
	CellSelector& selector = *scene->cellSelector_;
	if (selector.listener != nullptr &&
	    selector.listener != defaultCellListener()) {
		selector.resetKeyHold();
		selector.cancel();
		return true;
	}
	return false;
}

void GameScene::flash(int col) {
	if (scene != nullptr) {
		scene->lastFlashColor_ = col;
		++scene->flashCount_;
	}
}

void GameScene::updateMap() {
	if (scene != nullptr) {
		scene->mapDirty_ = true;
	}
}

void GameScene::updateMap(int cell) {
	if (scene != nullptr) {
		// M1 rebuilds the whole placeholder tilemap. `cell` is accepted for
		// Java's per-cell API and reserved for an incremental tilemap.
		(void)cell;
		scene->mapDirty_ = true;
	}
}

// Java: public static void updateFog() (:1488-1493)
void GameScene::updateFog() {
	if (scene != nullptr && scene->fog_ != nullptr) {
		scene->fog_->updateFog();
		// Java also updates scene.wallBlocking here; its occlusion atlas
		// texture is not wired into the placeholder scene yet.
	}
}

// Java: public static void updateFog(int x, int y, int w, int h) (:1495-1500)
void GameScene::updateFog(int x, int y, int w, int h) {
	if (scene != nullptr && scene->fog_ != nullptr) {
		scene->fog_->updateFogArea(x, y, w, h);
	}
}

// Java: public static void updateFog(int cell, int radius) (:1502-1507)
void GameScene::updateFog(int cell, int radius) {
	if (scene != nullptr && scene->fog_ != nullptr) {
		scene->fog_->updateFog(cell, radius);
	}
}

// Java: public static void afterObserve() (:1509-1523)
void GameScene::afterObserve() {
	if (scene == nullptr || Dungeon::level == nullptr) {
		return;
	}
	// Java: for (Mob mob : Dungeon.level.mobs) { if (mob.sprite != null)
	//           mob.sprite.visible = mob.sprite.visibleOutOfFFOV
	//               || Dungeon.level.heroFOV[mob.pos];
	//       if (mob instanceof Ghoul) ...updateVisibility...; }
	// MobSprite/CharSprite is not ported: spriteField() is always null, so the
	// visibility update and Ghoul's (also unported) life-link visibility are
	// skipped exactly as Java skips a null sprite.
}

watabou::noosa::particles::Emitter* GameScene::emitter() {
	if (scene == nullptr) {
		return nullptr;
	}
	return acquireEmitter(scene->emitterPool_, scene->effects);
}

watabou::noosa::particles::Emitter* GameScene::floorEmitter() {
	if (scene == nullptr) {
		return nullptr;
	}
	return acquireEmitter(scene->floorEmitterPool_, scene->effects);
}

int GameScene::flashCount() const {
	return flashCount_;
}

int GameScene::lastFlashColor() const {
	return lastFlashColor_;
}

spd::Ref<tiles::FogOfWar> GameScene::fogLayer() const {
	return fog_;
}

// Java (:221-779). The guard, the group ordering, the placeholder visuals and
// the fade are ported; the Java body's actor thread, sprites, panes and
// interlevel bookkeeping are not.
void GameScene::create() {
	ready_ = false;

	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		if (fallbackSceneFactory_ != nullptr) {
			PixelScene::switchNoFade(fallbackSceneFactory_);
		}
		inGameScene = false;
		return;
	}

	PixelScene::create();

	inGameScene = true;
	scene = this;

	// The scene layer now answers Level's `scene instanceof GameScene` seam
	// (Level.h; cleared again in destroy()).
	levels::Level::setGameSceneCheck(&gameSceneExists);

	// Ordered draw layers, back to front.
	terrain = spd::makeRef<watabou::noosa::Group>();
	add(terrain);

	heaps = spd::makeRef<watabou::noosa::Group>();
	add(heaps);

	mobs = spd::makeRef<watabou::noosa::Group>();
	add(mobs);

	effects = spd::makeRef<watabou::noosa::Group>();
	add(effects);

	// Fog of war (Java :340: fog = new FogOfWar( width, height ); add( fog )).
	fog_ = spd::makeRef<tiles::FogOfWar>(Dungeon::level->width(),
	                                    Dungeon::level->height());
	// The placeholder tilemap draws TILE_PX (8) per cell while FogOfWar is
	// built at DungeonTilemap::SIZE (16) per cell; scale the fog to the
	// placeholder world so the two layers line up.
	fog_->scale.set(static_cast<float>(TILE_PX) /
	                static_cast<float>(tiles::DungeonTilemap::SIZE));
	add(fog_);

	uiGroup = spd::makeRef<watabou::noosa::Group>();
	uiGroup->camera_ = uiCamera.get();
	add(uiGroup);

	// Placeholder tilemap (Java's DungeonTerrainTilemap and friends).
	mapDirty_ = true;
	rebuildTilemap();
	terrain->add(tilemap_);

	// Hero marker (the placeholder stand-in for Java's HeroSprite).
	heroMarker_ = spd::makeRef<watabou::noosa::ColorBlock>(
	    static_cast<float>(TILE_PX), static_cast<float>(TILE_PX),
	    kHeroMarkerColor);
	updateHeroMarker();
	mobs->add(heroMarker_);

	// HeroSprite (Java :304-308: hero = new HeroSprite(); hero.place(...);
	// hero.updateArmor(); mobs.add(hero)).
	//
	// SEAM(Wave 38 D): Char::move() and Char::moveSprite() refuse while
	// Char.sprite is non-null (Char.cpp), so keeping the back-reference would
	// freeze the hero's turn. The sprite keeps its own link to the hero (for
	// placement/update) but the hero's `sprite` field is cleared again; restore
	// it when Char's sprite branches are ported.
	heroSprite_ = spd::makeRef<actors::sprites::HeroSprite>();
	Dungeon::hero->sprite = nullptr;
	mobs->add(heroSprite_);

	// HUD. Java GameScene.create (:464-533): StatusPane on top, GameLog
	// bottom-left, AttackIndicator bottom-right and the Toolbar along the
	// bottom edge. The debug line below them is the port's leftover
	// placeholder text (no Java counterpart) kept for headless inspection.
	hudText_ = spd::makeRef<watabou::noosa::BitmapText>(std::string());
	hudText_->camera_ = uiCamera.get();
	hudText_->x = 2.0f;
	hudText_->y = 2.0f;
	updateHud();
	uiGroup->add(hudText_);

	const float uiW =
	    uiCamera != nullptr ? uiCamera->width
	                        : static_cast<float>(watabou::noosa::Game::width);
	const float uiH =
	    uiCamera != nullptr ? uiCamera->height
	                        : static_cast<float>(watabou::noosa::Game::height);

	statusPane_ = spd::makeRef<ui::StatusPane>(false);
	statusPane_->camera_ = uiCamera.get();
	statusPane_->setRect(0, 0, uiW, 0);
	uiGroup->add(statusPane_);

	toolbar_ = ui::Toolbar::create();
	toolbar_->camera_ = uiCamera.get();
	toolbar_->setRect(0, uiH - toolbar_->height(), uiW, toolbar_->height());
	uiGroup->add(toolbar_);

	gameLog_ = spd::makeRef<ui::GameLog>();
	gameLog_->camera_ = uiCamera.get();
	uiGroup->add(gameLog_);

	attackIndicator_ = ui::AttackIndicator::create();
	attackIndicator_->camera_ = uiCamera.get();
	uiGroup->add(attackIndicator_);

	// CellSelector (Java :380: add( cellSelector = new CellSelector( tiles ) )).
	// The target is a hidden DungeonTilemap mirroring Level::map (see
	// PlaceholderTilemap above); CellSelector's constructor also installs the
	// movement key listener and its pointer area.
	auto selectorTexture = spd::makeRef<watabou::noosa::Texture>(
	    spd::makeRef<watabou::noosa::Bitmap>(tiles::DungeonTilemap::SIZE,
	                                        tiles::DungeonTilemap::SIZE,
	                                        0xFF777777u));
	selectorMap_ = spd::makeRef<PlaceholderTilemap>(selectorTexture);
	selectorMap_->map(
	    std::vector<int>(Dungeon::level->map.begin(),
	                     Dungeon::level->map.end()),
	    Dungeon::level->width());
	selectorMap_->visible = false;
	terrain->add(selectorMap_);

	cellSelector_ = spd::makeRef<CellSelector>(selectorMap_);
	cellSelector_->listener = defaultCellListener();
	cellSelector_->enabled = Dungeon::hero->ready_;
	add(cellSelector_);

	// Java gets the scheduler seeded by Dungeon::switchLevel before the scene
	// boots. The port's newGame path does not go through switchLevel, so the
	// live scene seeds it here; Actor::init() is idempotent for actors already
	// scheduled. The hero-alive seam is what Java reads directly (:315).
	actors::Actor::setHeroAliveCheck(&heroAlive);
	actors::Actor::init();

	// Java snaps Camera.main to the hero after the sprites exist (:594-606).
	if (watabou::noosa::Camera::main != nullptr) {
		const watabou::utils::Point p =
		    Dungeon::level->cellToPoint(Dungeon::hero->pos);
		watabou::noosa::Camera::main->snapTo(
		    (static_cast<float>(p.x) + 0.5f) * static_cast<float>(TILE_PX),
		    (static_cast<float>(p.y) + 0.5f) * static_cast<float>(TILE_PX));
	}

	// Java updates the fog once the level is in place (:1369/:1384).
	updateFog();

	fadeIn();
}

// Java (:851-946). Ported: the guard, the map/hero refresh, the actor loop
// (single-threaded pump instead of the actor thread) and the cell selector's
// enabled flag. Tags and queued destruction are UI seams.
void GameScene::update() {
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr ||
	    scene == nullptr) {
		return;
	}

	PixelScene::update();

	if (mapDirty_) {
		rebuildTilemap();
	}
	updateHeroMarker();
	updateHud();

	// Java (:879-903) notifies the actor thread while the hero is alive and
	// the loop is not parked (`!Actor.processing()`). Single-threaded port:
	// pump bounded steps, stopping where the Java thread would park (an act
	// returning false). Hero::next() unparks, exactly like Java.
	if (Dungeon::hero->isAlive() && !actors::Actor::processing()) {
		int steps = 0;
		while (steps < kMaxActorStepsPerFrame && actors::Actor::processOne()) {
			++steps;
		}
	}

	// Java (:938): cellSelector.enable( Dungeon.hero.ready );
	if (cellSelector_ != nullptr) {
		cellSelector_->enable(Dungeon::hero->ready_);
	}
}

// Java (:781-797).
void GameScene::destroy() {
	if (scene == this) {
		scene = nullptr;
		// No live GameScene any more: Level's default check (Java's guard is
		// false whenever the scene is not a GameScene) comes back.
		levels::Level::setGameSceneCheck(nullptr);
	}
	inGameScene = false;
	ready_ = false;

	// Release the recycling pools before the effects group destroys its
	// children, so no emitter outlives the scene that owned it.
	emitterPool_.clear();
	floorEmitterPool_.clear();

	terrain = nullptr;
	heaps = nullptr;
	mobs = nullptr;
	effects = nullptr;
	uiGroup = nullptr;
	tilemap_ = nullptr;
	heroMarker_ = nullptr;
	hudText_ = nullptr;
	statusPane_ = nullptr;
	toolbar_ = nullptr;
	gameLog_ = nullptr;
	attackIndicator_ = nullptr;
	cellSelector_ = nullptr;
	selectorMap_ = nullptr;
	heroSprite_ = nullptr;
	fog_ = nullptr;

	// Drop the actor-loop seam installed by create(): later code falls back to
	// Java's "no hero" default until a live scene installs it again.
	actors::Actor::setHeroAliveCheck(nullptr);

	PixelScene::destroy();
}

// Java (:1032-1037). Java opens WndGame when nothing was cancelled; WndGame is
// not ported, so the fallback factory (the title scene seam) is the only
// representable destination.
void GameScene::onBackPressed() {
	if (showingWindow()) {
		return;
	}
	if (fallbackSceneFactory_ != nullptr) {
		watabou::noosa::Game::switchScene(fallbackSceneFactory_);
	}
}

void GameScene::rebuildTilemap() {
	if (Dungeon::level == nullptr) {
		return;
	}

	const int w = Dungeon::level->width();
	const int h = Dungeon::level->height();
	auto bitmap = spd::makeRef<watabou::noosa::Bitmap>(
	    w * TILE_PX, h * TILE_PX, 0xFF000000u);

	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			const size_t index = static_cast<size_t>(y * w + x);
			const int tile = index < Dungeon::level->map.size()
			                     ? Dungeon::level->map[index]
			                     : levels::Terrain::WALL;
			bitmap->fillRect(x * TILE_PX, y * TILE_PX, TILE_PX, TILE_PX,
			                 terrainColor(tile));
		}
	}

	auto texture = spd::makeRef<watabou::noosa::Texture>(bitmap);
	if (tilemap_ == nullptr) {
		tilemap_ = spd::makeRef<watabou::noosa::Image>(texture);
	} else {
		tilemap_->setTexture(texture);
	}
	mapDirty_ = false;
}

void GameScene::updateHeroMarker() {
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		return;
	}
	const watabou::utils::Point p =
	    Dungeon::level->cellToPoint(Dungeon::hero->pos);
	if (heroMarker_ != nullptr) {
		heroMarker_->x = static_cast<float>(p.x * TILE_PX);
		heroMarker_->y = static_cast<float>(p.y * TILE_PX);
	}
	// The HeroSprite follows the hero; its own move tween is a Char.seam, so
	// the scene re-places it each frame (the placeholder visual is the marker).
	if (heroSprite_ != nullptr) {
		heroSprite_->place(Dungeon::hero->pos);
	}
}

void GameScene::updateHud() {
	if (hudText_ == nullptr || Dungeon::hero == nullptr) {
		return;
	}
	const std::string text =
	    "DEPTH " + std::to_string(static_cast<int>(Dungeon::depth)) +
	    " HP " + std::to_string(static_cast<int>(Dungeon::hero->HP)) + "/" +
	    std::to_string(static_cast<int>(Dungeon::hero->HT));
	if (hudText_->text() != text) {
		hudText_->text(text);
	}
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
