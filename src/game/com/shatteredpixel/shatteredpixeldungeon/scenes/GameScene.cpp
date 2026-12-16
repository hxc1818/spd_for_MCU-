// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene (SPN v4.0.3),
// implementation. GameScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

#include <cstddef>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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

void GameScene::ready() {
	ready_ = true;
}

bool GameScene::isReady() {
	return ready_;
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

	// Ordered draw layers, back to front.
	terrain = spd::makeRef<watabou::noosa::Group>();
	add(terrain);

	heaps = spd::makeRef<watabou::noosa::Group>();
	add(heaps);

	mobs = spd::makeRef<watabou::noosa::Group>();
	add(mobs);

	effects = spd::makeRef<watabou::noosa::Group>();
	add(effects);

	uiGroup = spd::makeRef<watabou::noosa::Group>();
	uiGroup->camera_ = uiCamera.get();
	add(uiGroup);

	// Placeholder tilemap (Java's DungeonTerrainTilemap and friends).
	mapDirty_ = true;
	rebuildTilemap();
	terrain->add(tilemap_);

	// Hero marker (Java adds a HeroSprite to mobs).
	heroMarker_ = spd::makeRef<watabou::noosa::ColorBlock>(
	    static_cast<float>(TILE_PX), static_cast<float>(TILE_PX),
	    kHeroMarkerColor);
	updateHeroMarker();
	mobs->add(heroMarker_);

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

	// Java snaps Camera.main to the hero after the sprites exist (:594-606).
	if (watabou::noosa::Camera::main != nullptr) {
		const watabou::utils::Point p =
		    Dungeon::level->cellToPoint(Dungeon::hero->pos);
		watabou::noosa::Camera::main->snapTo(
		    (static_cast<float>(p.x) + 0.5f) * static_cast<float>(TILE_PX),
		    (static_cast<float>(p.y) + 0.5f) * static_cast<float>(TILE_PX));
	}

	fadeIn();
}

// Java (:851-946). Only the guard and the map/hero refresh are ported; the
// actor thread, tags, cell selector and queued destruction are not.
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
}

// Java (:781-797).
void GameScene::destroy() {
	if (scene == this) {
		scene = nullptr;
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
	if (heroMarker_ == nullptr || Dungeon::hero == nullptr ||
	    Dungeon::level == nullptr) {
		return;
	}
	const watabou::utils::Point p =
	    Dungeon::level->cellToPoint(Dungeon::hero->pos);
	heroMarker_->x = static_cast<float>(p.x * TILE_PX);
	heroMarker_->y = static_cast<float>(p.y * TILE_PX);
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
