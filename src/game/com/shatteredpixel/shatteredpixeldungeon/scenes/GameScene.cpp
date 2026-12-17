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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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
// group in Java's order (the pool only holds an extra reference). The pool is
// capped (GameScene::MAX_EMITTERS): at the cap a caller gets nullptr, which
// every Java emitter() call site already handles.
watabou::noosa::particles::Emitter* acquireEmitter(
    std::vector<spd::Ref<watabou::noosa::particles::Emitter>>& pool,
    const spd::Ref<watabou::noosa::Group>& group) {
	if (group == nullptr) {
		return nullptr;
	}
	for (auto& candidate : pool) {
		if (candidate != nullptr && !candidate->exists) {
			candidate->revive();
			// A dead emitter may have been killed mid-stream; never let the
			// old stream resume: every caller arms it with start()/burst().
			candidate->on = false;
			return candidate.get();
		}
	}
	if (pool.size() >=
	    static_cast<size_t>(GameScene::MAX_EMITTERS)) {
		return nullptr;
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
	// Java iterates Dungeon.level.mobs and reads mob.sprite. The port's
	// back-reference is a seam (Char::sprite stays null), so the scene's
	// tracked sprite list stands in for it: same visibility formula.
	for (const MobSpriteEntry& entry : scene->mobSprites_) {
		if (entry.mob == nullptr || entry.sprite == nullptr) {
			continue;
		}
		const int pos = entry.mob->pos;
		const bool inFov =
		    pos >= 0 &&
		    static_cast<size_t>(pos) < Dungeon::level->heroFOV.size() &&
		    Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
		entry.sprite->visible = entry.sprite->visibleOutOfFFOV || inFov;
	}
	// Java also updates Ghoul's life-link visibility for every Ghoul mob; the
	// Ghoul sprite helper is still a mob seam (Ghoul::updateVisibility).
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

// Java: public static void effect( Visual effect ) (:1204-1206)
void GameScene::effect(const spd::Ref<watabou::noosa::Gizmo>& effect) {
	if (scene == nullptr || scene->effects == nullptr || effect == nullptr) {
		return;
	}
	scene->effects->add(effect);
}

// Java: GameScene.add( EmoIcon icon ) (:1187-1189)
void GameScene::emoIcon(const spd::Ref<watabou::noosa::Gizmo>& icon) {
	if (scene == nullptr || icon == nullptr) {
		return;
	}
	watabou::noosa::Group* group = scene->emoicons_ != nullptr
	                                  ? scene->emoicons_.get()
	                                  : scene->effects.get();
	if (group != nullptr) {
		group->add(icon);
	}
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

actors::sprites::CharSprite* GameScene::charSprite(actors::Char* ch) const {
	if (ch == nullptr) {
		return nullptr;
	}
	for (const MobSpriteEntry& entry : mobSprites_) {
		if (entry.mob.get() == ch) {
			return entry.sprite.get();
		}
	}
	return nullptr;
}

int GameScene::mobSpriteCount() const {
	return static_cast<int>(mobSprites_.size());
}

actors::sprites::HeroSprite* GameScene::heroSprite() const {
	return heroSprite_.get();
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
	// SEAM(Wave 42 lane A): HeroSprite's constructor links itself to the hero
	// (ch.sprite = this) and Char::move() still refuses while Char.sprite is
	// non-null (Char.cpp), so the back-reference is cleared again right after.
	// The sprite keeps its own link to the hero for placement/update. Restore
	// it when Char's sprite branches are ported.
	heroSprite_ = spd::makeRef<actors::sprites::HeroSprite>();
	Dungeon::hero->sprite = nullptr;
	mobs->add(heroSprite_);

	// Java (:309-311): for (Mob mob : Dungeon.level.mobs) addMobSprite(mob).
	// Same back-reference seam: the sprites are scene-owned and linked
	// visually only (CharSprite::linkVisual), then kept placed in update().
	spriteLevel_ = Dungeon::level;
	for (const spd::Ref<actors::mobs::Mob>& mob : Dungeon::level->mobs) {
		if (mob != nullptr) {
			addMobSprite(mob);
		}
	}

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

	// Java (:371-378): the statuses/healthIndicators/emoicons groups are added
	// just before the cell selector. The port keeps only the emoicon layer;
	// it is appended after uiGroup so the earlier scene tests' pinned group
	// indices stay valid.
	emoicons_ = spd::makeRef<watabou::noosa::Group>();
	add(emoicons_);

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

	// Keep the mobs group in step with the level: new mobs get a sprite,
	// dead/departed ones are dropped (Java's addMobSprite/Mob.destroy paths).
	syncMobSprites();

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

	// Re-place the tracked mob sprites after the pump (their mobs may have
	// moved this frame).
	updateMobSprites();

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

	// Drop the sprite tracking while the groups still exist: the sprites go
	// back to the mobs Group (Java's scene teardown destroys them with it).
	clearMobSprites();
	spriteLevel_ = nullptr;
	emoicons_ = nullptr;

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

// Java: private synchronized void addMobSprite( Mob mob ) (:1077-1083).
void GameScene::addMobSprite(const spd::Ref<actors::mobs::Mob>& mob) {
	if (mob == nullptr) {
		return;
	}
	for (const MobSpriteEntry& entry : mobSprites_) {
		if (entry.mob == mob) {
			return;
		}
	}

	spd::Ref<actors::sprites::CharSprite> sprite = mob->newSprite();
	if (sprite == nullptr) {
		// Java's Reflection.newInstance always yields an instance; the C++
		// sprite registry has no class for this spriteClass (or it is null).
		// Nothing is drawn, the mob still acts -- a documented content seam.
		return;
	}

	// Java (:1079): sprite.visible = sprite.visibleOutOfFFOV ||
	// Dungeon.level.heroFOV[mob.pos];
	if (Dungeon::level != nullptr && mob->pos >= 0 &&
	    static_cast<size_t>(mob->pos) < Dungeon::level->heroFOV.size()) {
		sprite->visible =
		    sprite->visibleOutOfFFOV ||
		    Dungeon::level->heroFOV[static_cast<size_t>(mob->pos)] != 0;
	} else {
		sprite->visible = sprite->visibleOutOfFFOV;
	}

	if (mobs != nullptr) {
		mobs->add(sprite);
	}
	// Java: sprite.link( mob ). linkVisual() is link() minus the
	// Char::sprite back-reference that Char::move still refuses.
	sprite->linkVisual(*mob);
	mobSprites_.push_back(MobSpriteEntry{mob, sprite});

	// Java: sortMobSprites();
	sortMobSprites();
}

// Reconciles mobSprites_ with Dungeon.level.mobs: new mobs get a sprite, dead
// or departed ones are dropped. Java does this from GameScene.add(Mob) and
// Char.die/Mob.destroy; the port polls once per frame instead.
void GameScene::syncMobSprites() {
	if (Dungeon::level == nullptr) {
		clearMobSprites();
		return;
	}
	if (spriteLevel_ != Dungeon::level) {
		// Level change: Java throws the whole GameScene away. The port keeps
		// the scene and rebuilds the sprite layer for the new level.
		clearMobSprites();
		spriteLevel_ = Dungeon::level;
	}

	for (size_t i = 0; i < mobSprites_.size();) {
		const MobSpriteEntry& entry = mobSprites_[i];
		actors::mobs::Mob* const mob = entry.mob.get();
		actors::sprites::CharSprite* const sprite = entry.sprite.get();

		bool present = false;
		for (const spd::Ref<actors::mobs::Mob>& m : Dungeon::level->mobs) {
			if (m.get() == mob) {
				present = true;
				break;
			}
		}

		if (mob != nullptr && !mob->isAlive()) {
			// Java: Char.die -> sprite.die(); the fade tweener later erases
			// the sprite from the mobs group. Drop the raw char pointer first
			// so the fading sprite can never touch a destroyed mob.
			if (sprite != nullptr) {
				sprite->die();
				sprite->ch = nullptr;
			}
			mobSprites_.erase(mobSprites_.begin() +
			                  static_cast<std::ptrdiff_t>(i));
		} else if (!present) {
			if (sprite != nullptr) {
				sprite->killAndErase();
			}
			mobSprites_.erase(mobSprites_.begin() +
			                  static_cast<std::ptrdiff_t>(i));
		} else {
			++i;
		}
	}

	for (const spd::Ref<actors::mobs::Mob>& mob : Dungeon::level->mobs) {
		// Only living mobs get a sprite here. Java's addMobSprite is fed by
		// GameScene.add(Mob) for new spawns; a dead mob is normally gone from
		// level.mobs (Mob.destroy), but while it lingers it must not get the
		// sprite back that the loop above just dropped.
		if (mob != nullptr && mob->isAlive()) {
			addMobSprite(mob);
		}
	}
}

// Follows the mobs: Char::moveSprite is still refused for a linked sprite, so
// the scene re-places the tracked sprites every frame instead.
void GameScene::updateMobSprites() {
	for (const MobSpriteEntry& entry : mobSprites_) {
		if (entry.mob == nullptr || entry.sprite == nullptr) {
			continue;
		}
		entry.sprite->place(entry.mob->pos);
	}
}

// Java: public static void sortMobSprites() (:1086-1104). Java's comparator
// checks `instanceof Visual`; without RTTI the port relies on this group only
// holding Visual members (hero marker, hero sprite, char sprites).
void GameScene::sortMobSprites() {
	if (mobs == nullptr) {
		return;
	}
	mobs->sort([](watabou::noosa::Gizmo* a, watabou::noosa::Gizmo* b) -> int {
		watabou::noosa::Visual* const va =
		    a != nullptr ? static_cast<watabou::noosa::Visual*>(a) : nullptr;
		watabou::noosa::Visual* const vb =
		    b != nullptr ? static_cast<watabou::noosa::Visual*>(b) : nullptr;
		if (va != nullptr && vb != nullptr) {
			const float ya = va->y + va->heightScaled();
			const float yb = vb->y + vb->heightScaled();
			return ya < yb ? -1 : (ya > yb ? 1 : 0);
		}
		if (va != nullptr) {
			return -1;
		}
		if (vb != nullptr) {
			return 1;
		}
		return 0;
	});
}

void GameScene::clearMobSprites() {
	for (MobSpriteEntry& entry : mobSprites_) {
		if (entry.sprite == nullptr) {
			continue;
		}
		// Stop a running move first: its PosTweener lives in the group and
		// holds a raw pointer to the sprite.
		entry.sprite->interruptMotion();
		entry.sprite->killAndErase();
	}
	mobSprites_.clear();
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
