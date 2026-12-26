// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene (SPN v4.0.3),
// implementation. GameScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BannerSprites.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CheckedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Ripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/Guidebook.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DiscardedItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonWallsTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/GridTileMap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/RaisedTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallBlockingTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/WallOcclusionTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ActionIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Banner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CharHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GameLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/LootIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ResumeIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RightClickMenu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoMob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoPlant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/SkinnedBlock.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

// Headless fallback tile sheet. The real sheets load through Texture::get
// when the HAL asset loader is installed; without it (tests) every frame would
// sample the same texture, so this builds one distinguishable solid 16x16 cell
// per visual id instead. 16 columns x 16 rows cover every visual id the ported
// tilemaps produce (< 256). The colour is a deterministic function of the id:
// distinct ids never share a colour (red carries the low byte, green the next).
uint32_t fallbackTileColor(int visual) {
	const uint32_t v = static_cast<uint32_t>(visual) + 1u;
	return 0xFF000000u | ((v & 0xFFu) << 16) | (((v >> 8) & 0xFFu) << 8) | 0x80u;
}

const spd::Ref<watabou::noosa::Texture>& fallbackTileSheet() {
	static const spd::Ref<watabou::noosa::Texture> sheet = [] {
		const int cell = tiles::DungeonTilemap::SIZE;
		auto bitmap = spd::makeRef<watabou::noosa::Bitmap>(16 * cell, 16 * cell,
		                                                   0u);
		for (int i = 0; i < 16 * 16; ++i) {
			bitmap->fillRect((i % 16) * cell, (i / 16) * cell, cell, cell,
			                 fallbackTileColor(i));
		}
		return spd::makeRef<watabou::noosa::Texture>(bitmap);
	}();
	return sheet;
}

// The real sheet when the HAL asset loader is installed, the deterministic
// fallback otherwise (headless tests keep every film index valid).
spd::Ref<watabou::noosa::Texture> loadTileTexture(const char* assetName) {
	const spd::Ref<watabou::noosa::Texture> tex =
	    watabou::noosa::Texture::get(assetName);
	if (tex != nullptr) {
		return tex;
	}
	return fallbackTileSheet();
}

// WallOcclusionTilemap's frame 0 is the "nothing here" visual, fully
// transparent in the real occlusion_shadows.png, and the shadow frames are
// soft overlays. The shared fallback sheet is opaque (the terrain floor is
// frame 0), which would paint over the terrain in headless renders, so the
// occlusion layer gets a fully transparent fallback instead: its visuals are
// pinned through the tilemap data, never through pixels.
const spd::Ref<watabou::noosa::Texture>& fallbackTransparentSheet() {
	static const spd::Ref<watabou::noosa::Texture> sheet = [] {
		const int cell = tiles::DungeonTilemap::SIZE;
		auto bitmap =
		    spd::makeRef<watabou::noosa::Bitmap>(16 * cell, 16 * cell, 0u);
		return spd::makeRef<watabou::noosa::Texture>(bitmap);
	}();
	return sheet;
}

// Distinct solid blue fallback for the water SkinnedBlock in headless runs
// (green byte 0x50 distinguishes it from fallbackTileSheet()'s IDs 0..255).
const spd::Ref<watabou::noosa::Texture>& fallbackWaterTexture() {
	static const spd::Ref<watabou::noosa::Texture> tex = [] {
		auto bitmap = spd::makeRef<watabou::noosa::Bitmap>(16, 16, 0xFF205080u);
		return spd::makeRef<watabou::noosa::Texture>(bitmap);
	}();
	return tex;
}

spd::Ref<watabou::noosa::Texture> loadWaterTexture(const char* assetName) {
	if (assetName != nullptr) {
		const spd::Ref<watabou::noosa::Texture> tex =
		    watabou::noosa::Texture::get(assetName);
		if (tex != nullptr) {
			return tex;
		}
	}
	return fallbackWaterTexture();
}

// The world unit and the tilemaps' geometry are the same by construction now
// (see GameScene.h); this keeps a future change from drifting them apart.
static_assert(GameScene::TILE_PX == tiles::DungeonTilemap::SIZE,
              "GameScene::TILE_PX must equal DungeonTilemap::SIZE");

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

// Java's `group.recycle(Class)`: reuse the first dead member of exact type T
// or create a new one. Group::recycle<T>() uses a reflection-free type token
// (-fno-rtti) so mixed groups like `heaps` (ItemSprite + DiscardedItemSprite)
// never confuse types.
template <class T>
spd::Ref<T> acquireTyped(const spd::Ref<watabou::noosa::Group>& group) {
	if (group == nullptr) {
		return nullptr;
	}
	return group->recycle<T>();
}

// Defined after the examine helpers below; the default listener's right-click
// opens Java's cell context menu.
void openCellContextMenu(int cell);

// Java: GameScene.defaultCellListener (:1818-1929). onSelect hands the picked
// cell to Hero::handle and schedules the hero's turn; onRightClick opens the
// examine menu (RightClickMenu) for the cell.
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

	void onRightClick(std::optional<int32_t> cell) override {
		// Java: onRightClick( Integer cell ) (:1826-1928).
		if (!cell.has_value()) return;
		openCellContextMenu(*cell);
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

// Java's MeleeWeapon.Charger binary name -- the -fno-rtti class identity.
// File-local here just like in MeleeWeapon.cpp.
const char* const kChargerName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
    "MeleeWeapon$Charger";

// Java (:857): ActionIndicator.action instanceof MeleeWeapon.Charger.
// -fno-rtti has no instanceof. A Charger is the only Action that is also a
// Buff, the hero owns at most one Charger (Buff.affect keeps one per class),
// and the action slot holds the aliasing Ref Charger::actionRef() builds
// around its Action subobject -- so comparing addresses with that subobject is
// the same test while the Charger is alive.
bool actionIsCharger() {
	if (ui::ActionIndicator::action == nullptr || Dungeon::hero == nullptr) {
		return false;
	}
	const spd::Ref<actors::buffs::Buff> charger =
	    Dungeon::hero->buff(kChargerName);
	if (charger == nullptr) {
		return false;
	}
	auto* const meleeCharger =
	    static_cast<items::weapon::melee::MeleeWeapon::Charger*>(charger.get());
	return ui::ActionIndicator::action.get() ==
	       static_cast<ui::ActionIndicator::Action*>(meleeCharger);
}

// Upper bound on actor steps per frame. Java's actor thread runs until the
// hero parks; one frame here must stay bounded even if an actor keeps
// returning true without spending time.
constexpr int kMaxActorStepsPerFrame = 256;

// Java: Messages.get(StartScene.class, "new") and
// Messages.get(WndKeyBindings.class, "menu") in gameOver() (:1554, :1579).
const messages::MessageClass START_SCENE_MESSAGES{
    "com.shatteredpixel.shatteredpixeldungeon.scenes.StartScene", nullptr};
const messages::MessageClass WND_KEY_BINDINGS_MESSAGES{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings", nullptr};

// Java's two anonymous StyledButton subclasses in gameOver() override update()
// to tie the button alpha to the banner's fade: alpha(gameOver.am^2). C++
// keeps the same behaviour in a named subclass.
class GameOverButton : public ui::StyledButton {
public:
	GameOverButton(Chrome::Type type, const std::string& label,
	               const spd::Ref<ui::Banner>& banner)
	    : StyledButton(type, label, 9), banner_(banner) {}

	void update() override {
		alpha(banner_ != nullptr ? banner_->am * banner_->am : 1.0f);
		StyledButton::update();
	}

private:
	spd::Ref<ui::Banner> banner_;
};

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

// Java (:1416-1438): cancel what is pending, inherit the offset of a window
// that was just erased (or of an open one while the inventory is visible),
// then put the window on top. Java's erase() override records lastOffset when
// a Window leaves; Group::erase is not virtual in the port, so only the
// offsets recorded by centerNextWndOnInvPane()/nextWndOffset() and the
// still-open windows are inherited here (documented seam).
void GameScene::show(const spd::Ref<ui::Window>& wnd) {
	if (scene == nullptr || wnd == nullptr) {
		return;
	}
	cancel();

	// If a window is already present (or was just present) then inherit the
	// offset it had.
	if (scene->inventory != nullptr && scene->inventory->visible) {
		std::optional<watabou::utils::Point> offsetToInherit;
		for (int i = 0; i < scene->length; ++i) {
			watabou::noosa::Gizmo* const member = scene->get(i).get();
			if (ui::Window::isWindow(member)) {
				offsetToInherit.emplace(
				    static_cast<ui::Window*>(member)->getOffset());
			}
		}
		if (lastOffset.has_value()) {
			offsetToInherit.emplace(*lastOffset);
		}
		if (offsetToInherit.has_value() && !offsetToInherit->isZero()) {
			wnd->offset(*offsetToInherit);
			wnd->boundOffsetWithMargin(3);
		}
	}

	scene->addToFront(wnd);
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

// Java: public static boolean cancel() (:1692-1705).
bool GameScene::cancel() {
	if (scene != nullptr && scene->cellSelector_ != nullptr) {
		scene->cellSelector_->resetKeyHold();
	}
	if (Dungeon::hero != nullptr &&
	    (Dungeon::hero->curAction != nullptr || Dungeon::hero->resting)) {
		Dungeon::hero->curAction = nullptr;
		Dungeon::hero->resting = false;
		return true;
	}
	return cancelCellSelector();
}

// Java: public static void toggleInvPane() (:1462-1473). uiCamera is the
// reference frame for the toolbar position, exactly like Java.
void GameScene::toggleInvPane() {
	if (scene == nullptr || scene->inventory == nullptr) {
		return;
	}
	watabou::noosa::Camera* const ui = PixelScene::uiCamera.get();
	const float uiHeight =
	    ui != nullptr ? static_cast<float>(ui->height)
	                  : static_cast<float>(watabou::noosa::Game::height);
	if (scene->inventory->visible) {
		scene->inventory->visible = scene->inventory->active = invVisible =
		    false;
		if (scene->toolbar_ != nullptr) {
			scene->toolbar_->setPos(scene->toolbar_->left(),
			                        uiHeight - scene->toolbar_->height());
		}
	} else {
		scene->inventory->visible = scene->inventory->active = invVisible =
		    true;
		if (scene->toolbar_ != nullptr) {
			scene->toolbar_->setPos(
			    scene->toolbar_->left(),
			    scene->inventory->top() - scene->toolbar_->height());
		}
	}
	// Java: layoutTags(); -- re-flow the tag strip after the pane moves.
	layoutTags();
}

// Java: public static void layoutTags() (:964-1030).
void GameScene::layoutTags() {
	updateTags = false;

	if (scene == nullptr) return;

	const float uiW = uiCamera != nullptr
	                      ? static_cast<float>(uiCamera->width)
	                      : static_cast<float>(watabou::noosa::Game::width);

	// Java: move the camera centre up a bit while the full inventory pane is
	// open on a small screen, else restore it.
	if (scene->inventory != nullptr && scene->inventory->visible &&
	    uiCamera != nullptr && uiCamera->width < 460 &&
	    uiCamera->height < 300) {
		if (watabou::noosa::Camera::main != nullptr) {
			watabou::noosa::Camera::main->setCenterOffset(
			    0.0f,
			    static_cast<float>(std::min(300 - uiCamera->height,
			                                460 - uiCamera->width)) /
			        watabou::noosa::Camera::main->zoom);
		}
	} else if (watabou::noosa::Camera::main != nullptr) {
		watabou::noosa::Camera::main->setCenterOffset(0.0f, 0.0f);
	}

	// Java scales the platform's safe insets by 1/uiCamera.zoom. The HAL has
	// no system bars or cutouts, so every inset is 0 here.
	const float insetLeft = 0.0f;
	const float insetRight = 0.0f;

	const bool tagsOnLeft = SPDSettings::flipTags();
	const float tagWidth =
	    static_cast<float>(ui::Tag::SIZE) +
	    (tagsOnLeft ? insetLeft : insetRight);
	const float tagLeft = tagsOnLeft ? 0.0f : uiW - tagWidth;

	// Java: y = interfaceSize() == 0 ? toolbar.top()-2 : status.top()-2.
	// The port keeps StatusPane at the TOP of the screen (GameScene::create),
	// so status.top() is 0 and Java's desktop formula would stack the tags
	// off-screen; the toolbar's top edge is the bottom HUD anchor instead.
	const float y =
	    scene->toolbar_ != nullptr ? scene->toolbar_->top() - 2.0f : 0.0f;

	if (scene->gameLog_ != nullptr) {
		if (SPDSettings::interfaceSize() == 0) {
			if (tagsOnLeft) {
				scene->gameLog_->setRect(tagWidth, y, uiW - tagWidth - insetRight,
				                         0.0f);
			} else {
				scene->gameLog_->setRect(insetLeft, y, uiW - tagWidth - insetLeft,
				                         0.0f);
			}
		} else {
			if (tagsOnLeft) {
				scene->gameLog_->setRect(tagWidth, y, 160.0f - tagWidth, 0.0f);
			} else {
				scene->gameLog_->setRect(insetLeft, y, 160.0f - insetLeft, 0.0f);
			}
		}
	}

	float pos = scene->toolbar_ != nullptr ? scene->toolbar_->top() : 0.0f;

	if (scene->tagAttack_ && scene->attackIndicator_ != nullptr) {
		scene->attackIndicator_->setRect(tagLeft, pos - ui::Tag::SIZE, tagWidth,
		                                 ui::Tag::SIZE);
		scene->attackIndicator_->flip(tagsOnLeft);
		pos = scene->attackIndicator_->top();
	}
	if (scene->tagLoot_ && scene->lootIndicator_ != nullptr) {
		scene->lootIndicator_->setRect(tagLeft, pos - ui::Tag::SIZE, tagWidth,
		                               ui::Tag::SIZE);
		scene->lootIndicator_->flip(tagsOnLeft);
		pos = scene->lootIndicator_->top();
	}
	if (scene->tagAction_ && scene->actionIndicator_ != nullptr) {
		scene->actionIndicator_->setRect(tagLeft, pos - ui::Tag::SIZE,
		                                 tagWidth, ui::Tag::SIZE);
		scene->actionIndicator_->flip(tagsOnLeft);
		pos = scene->actionIndicator_->top();
	}
	if (scene->tagResume_ && scene->resumeIndicator_ != nullptr) {
		scene->resumeIndicator_->setRect(tagLeft, pos - ui::Tag::SIZE,
		                                 tagWidth, ui::Tag::SIZE);
		scene->resumeIndicator_->flip(tagsOnLeft);
	}
}

// Java: public static void centerNextWndOnInvPane() (:1475-1480).
void GameScene::centerNextWndOnInvPane() {
	if (scene != nullptr && scene->inventory != nullptr &&
	    scene->inventory->visible) {
		watabou::noosa::Camera* const ui = PixelScene::uiCamera.get();
		const int uiWidth =
		    ui != nullptr ? ui->width : watabou::noosa::Game::width;
		const int uiHeight =
		    ui != nullptr ? ui->height : watabou::noosa::Game::height;
		lastOffset.emplace(
		    static_cast<int>(scene->inventory->centerX()) - uiWidth / 2,
		    static_cast<int>(scene->inventory->centerY()) - uiHeight / 2);
	}
}

// Java: public static void nextWndOffset( Point ofs ) (:1482-1486).
void GameScene::nextWndOffset(const watabou::utils::Point& ofs) {
	if (scene != nullptr) {
		lastOffset.emplace(ofs);
	}
}

// Java: public static void handleCell( int cell ) (:1612-1614).
void GameScene::handleCell(int cell) {
	if (scene == nullptr || scene->cellSelector_ == nullptr) {
		return;
	}
	scene->cellSelector_->select(cell, watabou::input::PointerEvent::LEFT);
}

// Java: public static WndBag selectItem( WndBag.ItemSelector listener )
// (:1637-1653).
spd::Ref<windows::WndBag> GameScene::selectItem(
    const spd::Ref<windows::WndBag::ItemSelector>& listener) {
	cancel();

	if (scene != nullptr) {
		// The inventory pane takes the selector when it is open and no
		// window is in the way.
		if (scene->inventory != nullptr && scene->inventory->visible &&
		    !showingWindow()) {
			scene->inventory->setSelector(listener);
			return nullptr;
		}
		spd::Ref<windows::WndBag> wnd = windows::WndBag::getBag(listener);
		show(wnd);
		return wnd;
	}

	return nullptr;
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
	show(PixelScene::makeRestorableWindow<windows::WndGame>());
}

// Java: WndGame's settings button -> add( new WndSettings() ).
void GameScene::openSettingsWindow() {
	if (scene == nullptr) {
		return;
	}
	show(PixelScene::makeRestorableWindow<windows::WndSettings>());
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
		scene->showPromptToast(scene->prompt_.str());
	}
}

void GameScene::showPromptToast(const std::string& text) {
	if (promptToast_ != nullptr) {
		promptToast_->killAndErase();
		remove(promptToast_);
		promptToast_ = nullptr;
	}
	if (text.empty() || uiCamera == nullptr || toolbar_ == nullptr) {
		return;
	}
	class PromptToast : public ui::Toast {
	public:
		explicit PromptToast(const std::string& msg) : Toast(msg) {}

	protected:
		void onClose() override { GameScene::cancel(); }
	};
	auto toast = spd::makeRef<PromptToast>(text);
	toast->init();
	toast->camera_ = uiCamera.get();
	toast->setPos(
	    (static_cast<float>(uiCamera->width) - toast->width()) / 2.0f,
	    static_cast<float>(uiCamera->height) - 60.0f);
	if (inventory != nullptr && inventory->visible &&
	    toast->right() > inventory->left() - 10.0f) {
		toast->setPos(inventory->left() - toast->width() - 10.0f,
		              toast->top());
	}
	promptToast_ = toast;
	add(promptToast_);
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
	ui::QuickSlotButton::cancel();
	ui::InventoryPane::cancelTargeting();
	if (scene != nullptr && scene->toolbar_ != nullptr) {
		scene->toolbar_->examining = false;
	}
	if (tagDisappeared) {
		tagDisappeared = false;
		// Java: updateTags = true; -- force the tag strip to re-read the
		// indicator states on the next update().
		updateTags = true;
	}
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

// ---------------------------------------------------------------------------
// examineCell (:1726-1815). Java's `ArrayList<Object>` becomes a typed list
// because C++ has no common Object base (-fno-rtti).
// ---------------------------------------------------------------------------
namespace {

const messages::MessageClass kGameSceneMessages{
    "com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene", nullptr};

// One entry of Java's objects list, in Java's add order.
struct CellObject {
	enum class Type { CHAR, HERO, HEAP, PLANT, TRAP } type;
	actors::Char* ch = nullptr;
	items::Heap* heap = nullptr;
	plants::Plant* plant = nullptr;
	levels::traps::Trap* trap = nullptr;
};

// Java: private static ArrayList<Object> getObjectsAtCell( int cell )
// (:1756-1780).
std::vector<CellObject> getObjectsAtCell(int cell) {
	std::vector<CellObject> objects;
	if (Dungeon::level == nullptr || Dungeon::hero == nullptr) {
		return objects;
	}

	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch != nullptr && ch != Dungeon::hero.get()) {
		const bool inFov =
		    cell >= 0 &&
		    static_cast<size_t>(cell) < Dungeon::level->heroFOV.size() &&
		    Dungeon::level->heroFOV[static_cast<size_t>(cell)] != 0;
		if (inFov || actors::Char::hasProp(ch, actors::Char::Property::OBJECT)) {
			CellObject o;
			o.type = CellObject::Type::CHAR;
			o.ch = ch;
			objects.push_back(o);
		}
	}

	const spd::Ref<items::Heap> heap = Dungeon::level->heaps.get(cell);
	if (heap != nullptr && heap->seen) {
		CellObject o;
		o.type = CellObject::Type::HEAP;
		o.heap = heap.get();
		objects.push_back(o);
	}

	const spd::Ref<plants::Plant> plant = Dungeon::level->plants.get(cell);
	if (plant != nullptr) {
		CellObject o;
		o.type = CellObject::Type::PLANT;
		o.plant = plant.get();
		objects.push_back(o);
	}

	if (cell == Dungeon::hero->pos) {
		CellObject o;
		o.type = CellObject::Type::HERO;
		objects.push_back(o);
	}

	const spd::Ref<levels::traps::Trap> trap = Dungeon::level->traps.get(cell);
	if (trap != nullptr && trap->visible) {
		CellObject o;
		o.type = CellObject::Type::TRAP;
		o.trap = trap.get();
		objects.push_back(o);
	}

	return objects;
}

// Java: private static ArrayList<String> getObjectNames( ArrayList<Object> )
// (:1782-1792).
std::vector<std::string> getObjectNames(
    const std::vector<CellObject>& objects) {
	std::vector<std::string> names;
	for (const CellObject& o : objects) {
		switch (o.type) {
		case CellObject::Type::HERO:
			names.push_back(
			    messages::Messages::upperCase(Dungeon::hero->className())
			        .str());
			break;
		case CellObject::Type::CHAR:
			names.push_back(
			    messages::Messages::titleCase(o.ch->name()).str());
			break;
		case CellObject::Type::HEAP:
			names.push_back(
			    messages::Messages::titleCase(o.heap->title()).str());
			break;
		case CellObject::Type::PLANT:
			names.push_back(
			    messages::Messages::titleCase(o.plant->name()).str());
			break;
		case CellObject::Type::TRAP:
			names.push_back(
			    messages::Messages::titleCase(o.trap->name()).str());
			break;
		}
	}
	return names;
}

void examineObject(const CellObject& o);

// Java's anonymous WndOptions inside examineCell: onSelect examines the
// object at the picked index.
class ExamineOptions : public windows::WndOptions {
public:
	ExamineOptions(spd::Ref<watabou::noosa::Image> icon,
	               const std::string& title, const std::string& message,
	               const std::vector<std::string>& options,
	               std::vector<CellObject> objects)
	    : WndOptions(std::move(icon), title, message, options),
	      objects_(std::move(objects)) {}

protected:
	void onSelect(int index) override {
		windows::WndOptions::onSelect(index);
		if (index >= 0 && index < static_cast<int>(objects_.size())) {
			examineObject(objects_[static_cast<size_t>(index)]);
		}
	}

private:
	std::vector<CellObject> objects_;
};

// Java: public static void examineObject( Object o ) (:1794-1815).
void examineObject(const CellObject& o) {
	switch (o.type) {
	case CellObject::Type::HERO:
		GameScene::show(PixelScene::makeRestorableWindow<windows::WndHero>());
		return;
	case CellObject::Type::CHAR:
		// Java: o instanceof Mob && ((Mob)o).isActive(). No RTTI: every
		// non-hero Char on a level is a Mob (NPC extends Mob in Java), so
		// the downcast is by construction.
		if (o.ch != nullptr && o.ch->isActive()) {
			GameScene::show(spd::makeRef<windows::WndInfoMob>(
			    static_cast<actors::mobs::Mob&>(*o.ch)));
			// Java: a first Snake also flashes the Adventurer's Guide's
			// surprise-attack page. -fno-rtti: exact runtime class name
			// (Snake has no subclasses in this tree).
			if (std::strcmp(
			        o.ch->javaClassName(),
			        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
			        "Snake") == 0 &&
			    !journal::Document::isPageRead(
			        journal::Document::ADVENTURERS_GUIDE,
			        spd::String(journal::Document::GUIDE_SURPRISE_ATKS))) {
				GameScene::flashForDocument(
				    journal::Document::ADVENTURERS_GUIDE,
				    journal::Document::GUIDE_SURPRISE_ATKS);
			}
			return;
		}
		break;
	case CellObject::Type::HEAP:
		if (o.heap != nullptr && !o.heap->isEmpty()) {
			GameScene::show(spd::makeRef<windows::WndInfoItem>(*o.heap));
			return;
		}
		break;
	case CellObject::Type::PLANT:
		if (o.plant != nullptr) {
			GameScene::show(spd::makeRef<windows::WndInfoPlant>(*o.plant));
			// plants can be harmful to trample, so let the player ID just
			// by examine.
			if (const spd::Class* cls =
			        spd::findClass(o.plant->javaClassName())) {
				journal::Bestiary::setSeen(cls);
			}
			return;
		}
		break;
	case CellObject::Type::TRAP:
		if (o.trap != nullptr) {
			GameScene::show(spd::makeRef<windows::WndInfoTrap>(*o.trap));
			// traps are often harmful to trigger, so let the player ID just
			// by examine.
			if (const spd::Class* cls =
			        spd::findClass(o.trap->javaClassName())) {
				journal::Bestiary::setSeen(cls);
			}
			return;
		}
		break;
	}

	GameScene::show(spd::makeRef<windows::WndMessage>(
	    messages::Messages::get(&kGameSceneMessages, "dont_know").str()));
}

// Java: ((Mob) objects.get(0)).sprite(). The port reads Char::sprite (the
// scene-linked instance) instead of Mob::sprite(), which refuses when the
// mob's sprite class has no C++ port; a linked sprite is the same object
// Java's field holds. The menu gets an Image copy so it never reparents the
// scene-owned sprite.
spd::Ref<watabou::noosa::Image> mobImage(actors::Char* ch) {
	if (ch != nullptr && ch->sprite != nullptr) {
		return spd::makeRef<watabou::noosa::Image>(
		    static_cast<const watabou::noosa::Image&>(*ch->sprite));
	}
	return ui::get(ui::Icons::INFO);
}

// Java's anonymous RightClickMenu subclass inside defaultCellListener
// (:1896-1927): index 0 triggers the cell action, any other index examines the
// object at index-1 (or opens WndInfoCell when the cell is empty).
class CellContextMenu : public ui::RightClickMenu {
public:
	CellContextMenu(spd::Ref<watabou::noosa::Image> icon,
	                const std::string& title,
	                const std::vector<std::string>& options, int cell,
	                std::vector<CellObject> objects)
	    : RightClickMenu(std::move(icon), title, options),
	      cell_(cell),
	      objects_(std::move(objects)) {}

protected:
	void onSelect(int index) override {
		if (index == 0) {
			GameScene::handleCell(cell_);
		} else if (objects_.empty()) {
			GameScene::show(spd::makeRef<windows::WndInfoCell>(cell_));
		} else if (index - 1 >= 0 &&
		           index - 1 < static_cast<int>(objects_.size())) {
			examineObject(objects_[static_cast<size_t>(index - 1)]);
		}
	}

private:
	int cell_;
	std::vector<CellObject> objects_;
};

// Java: defaultCellListener.onRightClick( Integer cell ) (:1826-1928).
void openCellContextMenu(int cell) {
	if (Dungeon::level == nullptr || Dungeon::hero == nullptr ||
	    GameScene::scene == nullptr) {
		return;
	}
	if (cell < 0 || cell >= Dungeon::level->length() ||
	    (!Dungeon::level->visited[static_cast<size_t>(cell)] &&
	     !Dungeon::level->mapped[static_cast<size_t>(cell)])) {
		return;
	}

	const std::vector<CellObject> objects = getObjectsAtCell(cell);
	std::vector<std::string> textLines = getObjectNames(objects);

	// determine title and image
	std::string title;
	spd::Ref<watabou::noosa::Image> image;
	if (objects.empty()) {
		title = windows::WndInfoCell::cellName(cell);
		image = windows::WndInfoCell::cellImage(cell);
	} else if (objects.size() > 1) {
		title = messages::Messages::get(&kGameSceneMessages, "multiple").str();
		image = ui::get(ui::Icons::INFO);
	} else {
		title = textLines.front();
		textLines.erase(textLines.begin());
		switch (objects.front().type) {
		case CellObject::Type::HERO:
			image = actors::sprites::HeroSprite::avatar(*Dungeon::hero);
			break;
		case CellObject::Type::CHAR:
			image = mobImage(objects.front().ch);
			break;
		case CellObject::Type::HEAP:
			image = spd::makeRef<sprites::ItemSprite>(objects.front().heap);
			break;
		case CellObject::Type::PLANT:
		case CellObject::Type::TRAP:
			// Java (:1858-1861): TerrainFeaturesTilemap.tile(cell,
			// Dungeon.level.map[cell]). A null visual (or a sheet hole)
			// falls back to the base terrain image, which is what the
			// placeholder did for every cell.
			image = tiles::TerrainFeaturesTilemap::tile(
			    cell, Dungeon::level->map[static_cast<size_t>(cell)]);
			if (image == nullptr) {
				image = windows::WndInfoCell::cellImage(cell);
			}
			break;
		}
	}

	// determine first text line
	if (objects.empty()) {
		textLines.insert(
		    textLines.begin(),
		    messages::Messages::get(&kGameSceneMessages, "go_here").str());
	} else {
		switch (objects.front().type) {
		case CellObject::Type::HERO:
			textLines.insert(
			    textLines.begin(),
			    messages::Messages::get(&kGameSceneMessages, "cancel").str());
			break;
		case CellObject::Type::CHAR:
			if (objects.front().ch != nullptr &&
			    objects.front().ch->alignment !=
			        actors::Char::Alignment::ENEMY) {
				textLines.insert(
				    textLines.begin(),
				    messages::Messages::get(&kGameSceneMessages, "interact")
				        .str());
			} else {
				textLines.insert(
				    textLines.begin(),
				    messages::Messages::get(&kGameSceneMessages, "attack")
				        .str());
			}
			break;
		case CellObject::Type::HEAP: {
			const items::Heap::Type heapType =
			    objects.front().heap != nullptr ? objects.front().heap->type
			                                    : items::Heap::Type::HEAP;
			switch (heapType) {
			case items::Heap::Type::HEAP:
				textLines.insert(
				    textLines.begin(),
				    messages::Messages::get(&kGameSceneMessages, "pick_up")
				        .str());
				break;
			case items::Heap::Type::FOR_SALE:
				textLines.insert(
				    textLines.begin(),
				    messages::Messages::get(&kGameSceneMessages, "purchase")
				        .str());
				break;
			default:
				textLines.insert(
				    textLines.begin(),
				    messages::Messages::get(&kGameSceneMessages, "interact")
				        .str());
				break;
			}
			break;
		}
		case CellObject::Type::PLANT:
			textLines.insert(
			    textLines.begin(),
			    messages::Messages::get(&kGameSceneMessages, "trample").str());
			break;
		case CellObject::Type::TRAP:
			textLines.insert(
			    textLines.begin(),
			    messages::Messages::get(&kGameSceneMessages, "interact").str());
			break;
		}
	}

	// final text formatting
	const std::string examine =
	    messages::Messages::get(&kGameSceneMessages, "examine").str();
	if (objects.size() > 1) {
		const std::string first = textLines.front();
		textLines.erase(textLines.begin());
		textLines.insert(textLines.begin(),
		                 "_" + first + ":_ " + textLines.front());
		for (size_t i = 1; i < textLines.size(); ++i) {
			const std::string line = textLines[i];
			textLines.erase(textLines.begin() + static_cast<ptrdiff_t>(i));
			textLines.insert(textLines.begin() + static_cast<ptrdiff_t>(i),
			                 "_" + examine + ":_ " + line);
		}
	} else {
		const std::string first = textLines.front();
		textLines.erase(textLines.begin());
		textLines.insert(textLines.begin(), "_" + first + "_");
		textLines.insert(textLines.begin() + 1, "_" + examine + "_");
	}

	auto menu = spd::makeRef<CellContextMenu>(
	    std::move(image), title, textLines, cell, objects);
	GameScene::scene->addToFront(menu);
	menu->camera_ = PixelScene::uiCamera.get();
	const watabou::utils::PointF hovered =
	    watabou::input::PointerEvent::currentHoverPos();
	const watabou::utils::PointF mousePos =
	    menu->camera_ != nullptr
	        ? menu->camera_->screenToCamera(static_cast<int>(hovered.x),
	                                        static_cast<int>(hovered.y))
	        : hovered;
	menu->setPos(mousePos.x - 3.0f, mousePos.y - 3.0f);
}

}  // namespace

// Java: public static void examineCell( Integer cell ) (:1726-1754).
void GameScene::examineCell(std::optional<int32_t> cell) {
	if (!cell.has_value() || Dungeon::level == nullptr) {
		return;
	}
	const int c = *cell;
	// Java writes `cell > Dungeon.level.length()`, so cell == length() would
	// throw an ArrayIndexOutOfBoundsException at visited[cell]. The port
	// treats length() as out of range instead of indexing past the array.
	if (c < 0 || c >= Dungeon::level->length() ||
	    (!Dungeon::level->visited[static_cast<size_t>(c)] &&
	     !Dungeon::level->mapped[static_cast<size_t>(c)])) {
		return;
	}

	const std::vector<CellObject> objects = getObjectsAtCell(c);

	if (objects.empty()) {
		show(spd::makeRef<windows::WndInfoCell>(c));
	} else if (objects.size() == 1) {
		examineObject(objects[0]);
	} else {
		const std::vector<std::string> names = getObjectNames(objects);
		show(spd::makeRef<ExamineOptions>(
		    ui::get(ui::Icons::INFO),
		    messages::Messages::get(&kGameSceneMessages, "choose_examine")
		        .str(),
		    messages::Messages::get(&kGameSceneMessages, "multiple_examine")
		        .str(),
		    names, objects));
	}
}

// Java: public static void pickUp( Item item, int pos ) (:1282-1284): the
// toolbar animates the item flying from the heap cell to the inventory
// button. A no-op without an active scene, exactly like Java.
void GameScene::pickUp(const spd::Ref<items::Item>& item, int cell) {
	if (scene != nullptr && scene->toolbar_ != nullptr) {
		scene->toolbar_->pickup(item.get(), cell);
	}
}

// Java: public static void pickUpJournal( Item item, int pos ) (:1286-1288):
// hand the item to the menu pane's picked-up indicator.
void GameScene::pickUpJournal(const spd::Ref<items::Item>& item, int cell) {
	if (scene != nullptr && scene->menu != nullptr) {
		scene->menu->pickup(item, cell);
	}
}

// Java: public static void flashForDocument( Document doc, String page )
// (:1290-1304): a guidebook hint goes to the log (and the hero's status), and
// the journal button on the menu pane starts blinking for the page.
void GameScene::flashForDocument(journal::Document::Type doc,
                                 const std::string& page) {
	if (scene == nullptr) {
		return;
	}
	if (doc == journal::Document::ADVENTURERS_GUIDE) {
		const messages::MessageClass* const guidebook =
		    items::journal::Guidebook::staticMessageClass();
		if (page != journal::Document::GUIDE_INTRO) {
			if (SPDSettings::interfaceSize() == 0) {
				utils::GLog::p(
				    messages::Messages::get(guidebook, "hint_mobile"));
			} else {
				const std::string keyName =
				    watabou::input::KeyBindings::getKeyName(
				        watabou::input::KeyBindings::getFirstKeyForAction(
				            SPDAction::JOURNAL(),
				            watabou::input::ControllerHandler::
				                isControllerConnected()));
				utils::GLog::p(messages::Messages::get(
				    guidebook, "hint_desktop", spd::String(keyName)));
			}
		}
		if (Dungeon::hero != nullptr && Dungeon::hero->sprite != nullptr) {
			Dungeon::hero->sprite->showStatus(
			    actors::sprites::CharSprite::POSITIVE,
			    messages::Messages::get(guidebook, "hint_status"));
		}
	}
	// Java (:1302): scene.menu.flashForPage( doc, page ) -- the journal button
	// starts blinking for the page.
	if (scene->menu != nullptr) {
		scene->menu->flashForPage(doc, page);
	}
}

// Java: public static void updateKeyDisplay() (:1348-1350): the menu pane
// refreshes its journal button's key display. A no-op with no active scene.
void GameScene::updateKeyDisplay() {
	if (scene != nullptr && scene->menu != nullptr) {
		scene->menu->updateKeys();
	}
}

// Java: public static void updateAvatar() (:1356-1358):
//   if (scene != null && scene.status != null) scene.status.updateAvatar();
void GameScene::updateAvatar() {
	if (scene != nullptr && scene->statusPane_ != nullptr) {
		scene->statusPane_->updateAvatar();
	}
}

void GameScene::flash(int col) {
	if (scene != nullptr) {
		scene->lastFlashColor_ = col;
		++scene->flashCount_;
	}
}

// Java: private void showBanner( Banner banner ) (:1135-1143).
void GameScene::showBanner(const spd::Ref<ui::Banner>& banner) {
	if (banner == nullptr) {
		return;
	}
	banner->camera_ = uiCamera.get();

	const float offset = watabou::noosa::Camera::main != nullptr
	                         ? watabou::noosa::Camera::main->centerOffset.y
	                         : 0.0f;
	const float uiW = uiCamera != nullptr
	                      ? uiCamera->width
	                      : static_cast<float>(watabou::noosa::Game::width);
	const float uiH = uiCamera != nullptr
	                      ? uiCamera->height
	                      : static_cast<float>(watabou::noosa::Game::height);
	banner->x = align(uiCamera.get(),
	                  (uiW - banner->widthScaled()) / 2.0f);
	banner->y = align(
	    uiCamera.get(),
	    (uiH - banner->heightScaled()) / 2.0f - 32.0f - offset);

	addToFront(banner);
}

// Java: public static void gameOver() (:1547-1600).
void GameScene::gameOver() {
	if (scene == nullptr) {
		return;
	}

	const spd::Ref<ui::Banner> gameOverBanner =
	    spd::makeRef<ui::Banner>(*effects::BannerSprites::get(
	        effects::BannerSprites::Type::GAME_OVER));
	gameOverBanner->show(0x000000, 2.0f);
	scene->showBanner(gameOverBanner);

	const float uiW = uiCamera != nullptr
	                      ? uiCamera->width
	                      : static_cast<float>(watabou::noosa::Game::width);
	const float uiH = uiCamera != nullptr
	                      ? uiCamera->height
	                      : static_cast<float>(watabou::noosa::Game::height);
	const float offset = watabou::noosa::Camera::main != nullptr
	                         ? watabou::noosa::Camera::main->centerOffset.y
	                         : 0.0f;

	// Java: new StyledButton(GREY_BUTTON_TR, Messages.get(StartScene.class,
	// "new"), 9) whose onClick starts a fresh run.
	spd::Ref<GameOverButton> restart = spd::makeRef<GameOverButton>(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&START_SCENE_MESSAGES, "new").str(),
	    gameOverBanner);
	restart->init();
	restart->setOnClick([]() {
		if (Dungeon::hero == nullptr) {
			return;
		}
		GamesInProgress::selectedClass = Dungeon::hero->heroClass;
		GamesInProgress::curSlot = GamesInProgress::firstEmpty();
		watabou::noosa::Game::switchScene(&HeroSelectScene::createScene);
	});
	restart->icon(ui::get(ui::Icons::ENTER));
	restart->alpha(0.0f);
	restart->camera_ = uiCamera.get();
	restart->setSize(std::max(80.0f, restart->reqWidth()), 20.0f);
	restart->setPos(
	    align(uiCamera.get(), (uiW - restart->width()) / 2.0f),
	    align(uiCamera.get(),
	          (uiH - restart->height()) / 2.0f + 8.0f - offset));
	scene->add(restart);

	// Java: new StyledButton(GREY_BUTTON_TR, Messages.get(WndKeyBindings.class,
	// "menu"), 9) whose onClick opens the in-game menu.
	spd::Ref<GameOverButton> menu = spd::makeRef<GameOverButton>(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&WND_KEY_BINDINGS_MESSAGES, "menu").str(),
	    gameOverBanner);
	menu->init();
	menu->setOnClick([]() {
		GameScene::show(PixelScene::makeRestorableWindow<windows::WndGame>());
	});
	menu->icon(ui::get(ui::Icons::PREFS));
	menu->alpha(0.0f);
	menu->camera_ = uiCamera.get();
	menu->setSize(std::max(80.0f, menu->reqWidth()), 20.0f);
	menu->setPos(align(uiCamera.get(), (uiW - menu->width()) / 2.0f),
	             restart->bottom() + 2.0f);
	scene->add(menu);

	scene->gameOverShown_ = true;
	scene->gameOverBanner_ = gameOverBanner;
	scene->gameOverRestart_ = restart;
	scene->gameOverMenu_ = menu;
}

void GameScene::bossSlain() {
	if (scene != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->isAlive()) {
		const spd::Ref<ui::Banner> banner =
		    spd::makeRef<ui::Banner>(*effects::BannerSprites::get(
		        effects::BannerSprites::Type::BOSS_SLAIN));
		banner->show(0xFFFFFF, 0.3f, 5.0f);
		scene->showBanner(banner);
		watabou::noosa::Sample::instance().play(Assets::Sounds::BOSS);
	}
}

bool GameScene::gameOverShown() const {
	return gameOverShown_;
}

spd::Ref<ui::Banner> GameScene::gameOverBanner() const {
	return gameOverBanner_;
}

spd::Ref<ui::StyledButton> GameScene::gameOverRestartButton() const {
	return gameOverRestart_;
}

spd::Ref<ui::StyledButton> GameScene::gameOverMenuButton() const {
	return gameOverMenu_;
}

// Java: public static void updateMap() (:1373-1386): update every terrain
// layer and the fog.
void GameScene::updateMap() {
	if (scene != nullptr) {
		scene->remapTilemaps();
		updateFog();
	}
}

// Java: public static void updateMap( int cell ) (:1388-1402): update the
// cell's neighbourhood on every layer and the fog around it.
void GameScene::updateMap(int cell) {
	if (scene != nullptr) {
		scene->remapTilemapCell(cell);
		// Java: //update adjacent cells too -> updateFog( cell, 1 ).
		updateFog(cell, 1);
	}
}

// Java: public static void updateFog() (:1488-1493)
void GameScene::updateFog() {
	if (scene != nullptr) {
		if (scene->fog_ != nullptr) {
			scene->fog_->updateFog();
		}
		if (scene->wallBlocking_ != nullptr) {
			scene->wallBlocking_->updateMap();
		}
	}
}

// Java: public static void updateFog(int x, int y, int w, int h) (:1495-1500)
void GameScene::updateFog(int x, int y, int w, int h) {
	if (scene != nullptr) {
		if (scene->fog_ != nullptr) {
			scene->fog_->updateFogArea(x, y, w, h);
		}
		if (scene->wallBlocking_ != nullptr) {
			scene->wallBlocking_->updateArea(x, y, w, h);
		}
	}
}

// Java: public static void updateFog(int cell, int radius) (:1502-1507)
void GameScene::updateFog(int cell, int radius) {
	if (scene != nullptr) {
		if (scene->fog_ != nullptr) {
			scene->fog_->updateFog(cell, radius);
		}
		if (scene->wallBlocking_ != nullptr) {
			scene->wallBlocking_->updateArea(cell, radius);
		}
	}
}

// Java: public static void plantSeed( int cell ) (:1404-1408)
void GameScene::plantSeed(int cell) {
	if (scene != nullptr && scene->terrainFeatures_ != nullptr) {
		scene->terrainFeatures_->growPlant(cell);
	}
}

// Java: public static void afterObserve() (:1509-1523)
void GameScene::afterObserve() {
	if (scene == nullptr || Dungeon::level == nullptr) {
		return;
	}
	// Java iterates Dungeon.level.mobs and reads mob.sprite. The port's tracked
	// list holds the same scene-owned sprites (addMobSprite links each one), so
	// it stands in for the level walk: same visibility formula.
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
	// Java (:1515-1519): every Ghoul's life links update their visibility
	// inside the same mob loop. The port's loop walks the tracked sprites, so
	// lane B's level-wide helper does the Ghoul half.
	actors::mobs::Ghoul::updateLifeLinkVisibility(*Dungeon::level);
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
	watabou::noosa::Group* group = scene->emoicons != nullptr
	                                  ? scene->emoicons.get()
	                                  : scene->effects.get();
	if (group != nullptr) {
		group->add(icon);
	}
}

// Java: public static void add( Blob gas ) (:1147-1152)
void GameScene::add(const spd::Ref<actors::blobs::Blob>& gas) {
	if (gas == nullptr) {
		spd::throwJavaException("NullPointerException",
			"GameScene::add(Blob): gas is null");
	}
	actors::Actor::add(gas);
	if (scene != nullptr) {
		scene->addBlobSprite(gas);
	}
}

// Java: public static void add( Heap heap ) (:1154-1160)
void GameScene::add(const spd::Ref<items::Heap>& heap) {
	if (scene != nullptr) {
		if (heap == nullptr) {
			spd::throwJavaException("NullPointerException",
				"GameScene::add(Heap): heap is null");
		}
		// heaps that aren't added as part of levelgen don't count for the
		// exploration bonus
		heap->autoExplored = true;
		scene->addHeapSprite(heap);
	}
}

// Java: public static void discard( Heap heap ) (:1162-1166)
void GameScene::discard(const spd::Ref<items::Heap>& heap) {
	if (scene != nullptr) {
		scene->addDiscardedSprite(heap);
	}
}

// Java: public static void add( Mob mob ) (:1168-1170)
void GameScene::add(const spd::Ref<actors::mobs::Mob>& mob) {
	add(mob, 0.0f);
}

// Java: public static void addSprite( Mob mob ) (:1172-1174):
//   scene.addMobSprite( mob );
// Unlike add(Mob) this neither puts the mob on the level nor schedules it: the
// Ghoul life link attaches a sprite to an already-downed Ghoul. Java
// dereferences the static scene without a check; the port turns that into the
// same NullPointerException instead of reading through a null pointer.
void GameScene::addSprite(const spd::Ref<actors::mobs::Mob>& mob) {
	if (scene == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GameScene::addSprite(): scene is null (Java NPEs at "
			"scene.addMobSprite, GameScene.java:1173)");
	}
	// The pin keeps the per-frame reconcile from dropping the sprite while the
	// mob (a downed Ghoul) is out of level.mobs but still alive.
	scene->addMobSprite(mob, true);
}

// Java: public static void add( Mob mob, float delay ) (:1176-1185)
void GameScene::add(const spd::Ref<actors::mobs::Mob>& mob, float delay) {
	if (mob == nullptr || Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GameScene::add(Mob): mob or Dungeon.level is null");
	}
	Dungeon::level->mobs.add(mob);
	// mobs added on partial turns wait until next full turn to act
	// Java: delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
	delay = static_cast<float>(
	            std::ceil(static_cast<double>(actors::Actor::now() + delay))) -
	        actors::Actor::now();
	if (scene != nullptr) {
		scene->addMobSprite(mob);
		actors::Actor::addDelayed(mob, delay);
		mob->spendToWhole();
	}
}

// Java: public static void add( CharHealthIndicator indicator )
// (:1191-1193)
void GameScene::add(const spd::Ref<ui::CharHealthIndicator>& indicator) {
	if (scene != nullptr && indicator != nullptr &&
	    scene->healthIndicators != nullptr) {
		scene->healthIndicators->add(indicator);
	}
}

// Java: public static Ripple ripple( int pos ) (:1244-1250)
effects::Ripple* GameScene::ripple(int pos) {
	if (scene == nullptr) {
		return nullptr;
	}
	spd::Ref<effects::Ripple> ripple = acquireTyped<effects::Ripple>(
		scene->ripples);
	if (ripple != nullptr) {
		ripple->reset(pos);
	}
	return ripple.get();
}

// Java: public static CheckedCell checkedCell( int pos, int source )
// (:1212-1220)
effects::CheckedCell* GameScene::checkedCell(int pos, int source) {
	if (scene == nullptr) {
		return nullptr;
	}
	spd::Ref<effects::CheckedCell> check =
		acquireTyped<effects::CheckedCell>(scene->checkedCells);
	if (check == nullptr) {
		return nullptr;
	}
	check->revive();
	check->reset(pos, source);
	return check.get();
}

// Java: public static TargetedCell targetedCell( int pos, int color, float delay )
// (:1222-1224) -- Java ignores the color too.
effects::TargetedCell* GameScene::targetedCell(int pos, int color,
                                               float delay) {
	(void)color;
	return targetedCell(pos, delay);
}

// Java: public static TargetedCell targetedCell( int pos, float delay )
// (:1226-1242)
effects::TargetedCell* GameScene::targetedCell(int pos, float delay) {
	if (scene == nullptr) {
		return nullptr;
	}
	// Java: synchronized (TargetedCell.cells) { if (containsKey(pos)) {
	//   cell = get(pos); cell.reset(pos, Actor.now()+delay); return cell; } }
	// The port is single-threaded, so the lock is dropped (SparseArray.h).
	effects::TargetedCell** const existing =
		effects::TargetedCell::cells.find(pos);
	if (existing != nullptr && *existing != nullptr) {
		effects::TargetedCell* const cell = *existing;
		cell->reset(pos, actors::Actor::now() + delay);
		return cell;
	}
	spd::Ref<effects::TargetedCell> cell =
		acquireTyped<effects::TargetedCell>(scene->targetedCells);
	if (cell == nullptr) {
		return nullptr;
	}
	// Java's recycle() hands out a dead member and TargetedCell.reset() does
	// not revive it; the group's killAndErase() normally removes dead cells
	// from the group entirely, so this is the defensive revive for a member
	// that was killed without being erased.
	cell->revive();
	cell->reset(pos, actors::Actor::now() + delay);
	return cell.get();
}

// Java: public static FloatingText status() (:1278-1280)
spd::Ref<effects::FloatingText> GameScene::status() {
	if (scene == nullptr) {
		return nullptr;
	}
	return acquireTyped<effects::FloatingText>(scene->statuses);
}

// Java: public static synchronized SpellSprite spellSprite() (:1254-1256)
spd::Ref<effects::SpellSprite> GameScene::spellSprite() {
	if (scene == nullptr) {
		// Java dereferences scene here; null is the headless no-op.
		return nullptr;
	}
	return acquireTyped<effects::SpellSprite>(scene->spells);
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

tiles::DungeonTerrainTilemap* GameScene::terrainTilemap() const {
	return terrainTilemap_.get();
}

tiles::GridTileMap* GameScene::visualGridTilemap() const {
	return visualGrid_.get();
}

tiles::DungeonWallsTilemap* GameScene::wallsTilemap() const {
	return wallsTilemap_.get();
}

tiles::TerrainFeaturesTilemap* GameScene::terrainFeaturesTilemap() const {
	return terrainFeatures_.get();
}

tiles::RaisedTerrainTilemap* GameScene::raisedTerrainTilemap() const {
	return raisedTerrain_.get();
}

tiles::WallOcclusionTilemap* GameScene::occlusionTilemap() const {
	return occlusion_.get();
}

tiles::WallBlockingTilemap* GameScene::wallBlockingTilemap() const {
	return wallBlocking_.get();
}

ui::InventoryPane* GameScene::inventoryPane() const {
	return inventory.get();
}

ui::MenuPane* GameScene::menuPane() const {
	return menu.get();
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

ui::AttackIndicator* GameScene::attackTag() const {
	return attackIndicator_.get();
}

ui::LootIndicator* GameScene::lootTag() const {
	return lootIndicator_.get();
}

ui::ActionIndicator* GameScene::actionTag() const {
	return actionIndicator_.get();
}

ui::ResumeIndicator* GameScene::resumeTag() const {
	return resumeIndicator_.get();
}

ui::Toolbar* GameScene::toolbar() const {
	return toolbar_.get();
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

	// Java (:228): Dungeon.level.playLevelMusic(); -- the first statement
	// after the guard, before super.create().
	Dungeon::level->playLevelMusic();

	PixelScene::create();

	inGameScene = true;
	scene = this;

	// The scene layer now answers Level's `scene instanceof GameScene` seam
	// (Level.h; cleared again in destroy()).
	levels::Level::setGameSceneCheck(&gameSceneExists);

	// Ordered draw layers, back to front.
	terrain = spd::makeRef<watabou::noosa::Group>();
	add(terrain);

	// Java :252-257: water = new SkinnedBlock( w*SIZE, h*SIZE, waterTex() );
	// water.autoAdjust = true; terrain.add( water ).
	waterOfs_ = 0.0f;
	water_ = spd::makeRef<watabou::noosa::SkinnedBlock>(
	    static_cast<float>(Dungeon::level->width() * TILE_PX),
	    static_cast<float>(Dungeon::level->height() * TILE_PX),
	    loadWaterTexture(Dungeon::level->waterTex()));
	water_->autoAdjust = true;
	terrain->add(water_);

	// Java :258-260: ripples = new Group(); terrain.add( ripples ).
	ripples = spd::makeRef<watabou::noosa::Group>();
	terrain->add(ripples);

	// Java :262-265: DungeonTileSheet.setupVariance(...); tiles = new
	// DungeonTerrainTilemap(); terrain.add( tiles ).
	// The variance table is global state the terrain visuals (and the
	// examine window's tile lookup) read; DungeonTileSheet::getVisualWithAlts
	// refuses without it.
	tiles::DungeonTileSheet::setupVariance(Dungeon::level->length(),
	                                      Dungeon::seedCurDepth());

	// Java levels always run cleanWalls() in Level::create(), so discoverable
	// is populated before the tilemaps read it. A hand-built level (tests,
	// tools) can leave it empty; fill only a stale array, never override level
	// gen's own values. The wall-blocking layer below reads it from its
	// constructor, so this runs before the stack is built.
	if (Dungeon::level->discoverable.size() !=
	    static_cast<size_t>(Dungeon::level->length())) {
		Dungeon::level->cleanWalls();
	}

	// The real terrain stack in Java's relative paint order. Every layer is
	// built at DungeonTilemap.SIZE (16) cell geometry and scaled by
	// TILE_PX / SIZE when it joins the scene (1 at the current world scale).
	const float tileScale = static_cast<float>(TILE_PX) /
	                        static_cast<float>(tiles::DungeonTilemap::SIZE);

	// Java :34-40 reads Dungeon.level.tilesTex() and lets Assets load it.
	// Without the HAL asset loader (headless tests) the deterministic
	// fallback sheet keeps every visual id distinguishable.
	spd::Ref<watabou::noosa::Texture> terrainTexture;
	const char* const tilesTex = Dungeon::level->tilesTex();
	if (tilesTex != nullptr) {
		terrainTexture = watabou::noosa::Texture::get(tilesTex);
	}
	if (terrainTexture == nullptr) {
		terrainTexture = fallbackTileSheet();
	}

	auto addCustomLayer =
	    [&](const spd::ArrayList<spd::Ref<tiles::CustomTilemap>>& list) {
		    for (const spd::Ref<tiles::CustomTilemap>& ct : list) {
			    if (ct != nullptr && ct->resolveTexture()) {
				    spd::Ref<watabou::noosa::Tilemap> vis = ct->create();
				    if (vis != nullptr) {
					    vis->x *= tileScale;
					    vis->y *= tileScale;
					    vis->scale.set(tileScale, tileScale);
					    terrain->add(vis);
					    customTileVisuals_.push_back(vis);
				    }
			    }
		    }
	    };

	// Java :264-265. Its static instance backs DungeonTerrainTilemap::tile()
	// (WndInfoCell) and it is the CellSelector's target below, like Java.
	terrainTilemap_ = spd::makeRef<tiles::DungeonTerrainTilemap>(terrainTexture);
	terrainTilemap_->scale.set(tileScale, tileScale);
	terrain->add(terrainTilemap_);
	addCustomLayer(Dungeon::level->customTiles);

	// Java :270-271: visualGrid = new GridTileMap(); terrain.add( visualGrid ).
	// GridTileMap reads Assets.Environment.VISUAL_GRID; the grid is a
	// translucent overlay, so the opaque fallback sheet would paint over the
	// terrain in headless renders and it gets the transparent fallback
	// (the occlusion layer's policy -- visuals are pinned through the tilemap
	// data, never through pixels).
	spd::Ref<watabou::noosa::Texture> gridTexture =
	    watabou::noosa::Texture::get(Assets::Environment::VISUAL_GRID);
	if (gridTexture == nullptr) {
		gridTexture = fallbackTransparentSheet();
	}
	visualGrid_ = spd::makeRef<tiles::GridTileMap>(gridTexture);
	visualGrid_->scale.set(tileScale, tileScale);
	terrain->add(visualGrid_);

	// Java :273-274: occlusion = new WallOcclusionTilemap();
	// terrain.add( occlusion ). The transparent fallback keeps the headless
	// render free of its soft shadow overlay (see the helper above).
	spd::Ref<watabou::noosa::Texture> occlusionTexture =
	    watabou::noosa::Texture::get(Assets::Environment::OCCLUSION_SHADOWS);
	if (occlusionTexture == nullptr) {
		occlusionTexture = fallbackTransparentSheet();
	}
	occlusion_ = spd::makeRef<tiles::WallOcclusionTilemap>(occlusionTexture);
	occlusion_->scale.set(tileScale, tileScale);
	terrain->add(occlusion_);

	// Java :276-277: terrainFeatures = new TerrainFeaturesTilemap(
	// Dungeon.level.plants, Dungeon.level.traps ); terrain.add( terrainFeatures ).
	terrainFeatures_ = spd::makeRef<tiles::TerrainFeaturesTilemap>(
	    &Dungeon::level->plants, &Dungeon::level->traps);
	terrainFeatures_->scale.set(tileScale, tileScale);
	terrain->add(terrainFeatures_);
	addCustomLayer(Dungeon::level->customTerrain);

	// Java :313-314: raisedTerrain = new RaisedTerrainTilemap();
	// add( raisedTerrain ).
	raisedTerrain_ = spd::makeRef<tiles::RaisedTerrainTilemap>(
	    loadTileTexture(Assets::Environment::RAISED_TERRAIN));
	raisedTerrain_->scale.set(tileScale, tileScale);
	terrain->add(raisedTerrain_);

	// Java :316-317: walls = new DungeonWallsTilemap(); add( walls ). Java adds
	// it directly to the scene above the mobs group; the port keeps it in the
	// terrain group (still after the layers it overhangs) to keep the
	// top-level indices pinned by tests/scenes/test_game_scene.cpp.
	wallsTilemap_ = spd::makeRef<tiles::DungeonWallsTilemap>(terrainTexture);
	wallsTilemap_->scale.set(tileScale, tileScale);
	terrain->add(wallsTilemap_);
	addCustomLayer(Dungeon::level->customWalls);

	// Java :325-326: wallBlocking = new WallBlockingTilemap();
	// add( wallBlocking ). Driven by updateFog() below, like Java.
	wallBlocking_ = spd::makeRef<tiles::WallBlockingTilemap>(
	    loadTileTexture(Assets::Environment::WALL_BLOCKING));
	wallBlocking_->scale.set(tileScale, tileScale);
	terrain->add(wallBlocking_);

	heaps = spd::makeRef<watabou::noosa::Group>();
	add(heaps);

	// Java :291-293: every heap on the level gets its ItemSprite.
	for (const spd::Ref<items::Heap>& heap : Dungeon::level->heaps.valueList()) {
		if (heap != nullptr) {
			addHeapSprite(heap);
		}
	}

	mobs = spd::makeRef<watabou::noosa::Group>();
	add(mobs);

	effects = spd::makeRef<watabou::noosa::Group>();
	add(effects);

	// Fog of war (Java :340: fog = new FogOfWar( width, height ); add( fog )).
	fog_ = spd::makeRef<tiles::FogOfWar>(Dungeon::level->width(),
	                                    Dungeon::level->height());
	// FogOfWar already draws DungeonTilemap.SIZE per cell (its own scale is
	// SIZE / PIX_PER_TILE), so only rescale it when the world is not 16 px.
	if (tileScale != 1.0f) {
		fog_->scale.set(fog_->scale.x * tileScale, fog_->scale.y * tileScale);
	}
	add(fog_);

	uiGroup = spd::makeRef<watabou::noosa::Group>();
	uiGroup->camera_ = uiCamera.get();
	add(uiGroup);

	// Java (:296-346, :371-378): the late groups. The port appends them after
	// uiGroup so the group indices pinned by tests/scenes/test_game_scene.cpp
	// stay valid: emoicons is 6, then gases, statuses, healthIndicators,
	// the TargetHealthIndicator and spells. They exist before the mob sprites
	// are linked (link() adds health bars).
	emoicons = spd::makeRef<watabou::noosa::Group>();
	add(emoicons);

	gases = spd::makeRef<watabou::noosa::Group>();
	add(gases);

	statuses = spd::makeRef<watabou::noosa::Group>();
	add(statuses);

	healthIndicators = spd::makeRef<watabou::noosa::Group>();
	add(healthIndicators);

	// Java (:374-376): add( healthIndicators );
	// //always appears ontop of other health indicators
	// add( new TargetHealthIndicator() );
	// Its constructor installs the singleton QuickSlotButton targets; the
	// scene's member list owns it, the raw member only unregisters it.
	const spd::Ref<ui::TargetHealthIndicator> targetHealthIndicator =
		spd::makeRef<ui::TargetHealthIndicator>();
	targetHealthIndicator_ = targetHealthIndicator.get();
	add(targetHealthIndicator);

	// Java (:343-344): spells = new Group(); add( spells ). Appended after
	// the earlier groups to keep the pinned indices of the scene tests.
	spells = spd::makeRef<watabou::noosa::Group>();
	add(spells);

	// Java (:351-356): targetedCells = new Group(); add( targetedCells );
	// for (TargetedCell cell : TargetedCell.cells.valueList()){
	//   cell.reset(cell.pos, cell.time); targetedCells.add(cell); }
	// Appended after spells for the same pinned-index reason as above.
	targetedCells = spd::makeRef<watabou::noosa::Group>();
	add(targetedCells);
	// The static table is a non-owning index (TargetedCell.h): Level owns the
	// Refs its restore created, and this group becomes their runtime owner.
	if (Dungeon::level != nullptr) {
		std::vector<spd::Ref<effects::TargetedCell>> restored;
		restored.swap(Dungeon::level->targetedCells);
		for (const spd::Ref<effects::TargetedCell>& cell : restored) {
			if (cell == nullptr) {
				continue;
			}
			cell->reset(cell->pos, cell->time);
			targetedCells->add(cell);
		}
	}

	// Java (:348-349): checkedCells = new Group(); add( checkedCells );
	// Appended after targetedCells to keep the pinned indices of the earlier
	// scene groups (the same policy emoicons/spells/targetedCells followed).
	checkedCells = spd::makeRef<watabou::noosa::Group>();
	add(checkedCells);

	// Hero marker (the placeholder stand-in for Java's HeroSprite).
	heroMarker_ = spd::makeRef<watabou::noosa::ColorBlock>(
	    static_cast<float>(TILE_PX), static_cast<float>(TILE_PX),
	    kHeroMarkerColor);
	updateHeroMarker();
	mobs->add(heroMarker_);

	// HeroSprite (Java :304-308: hero = new HeroSprite(); hero.place(...);
	// hero.updateArmor(); mobs.add(hero)). HeroSprite::link() sets the
	// Char.sprite back-reference; Char::move()/moveSprite() now honour it.
	heroSprite_ = spd::makeRef<actors::sprites::HeroSprite>();
	if (heroSprite_ != nullptr && heroSprite_->texture != nullptr &&
	    heroMarker_ != nullptr) {
		heroMarker_->visible = false;
	}
	mobs->add(heroSprite_);

	// Java (:309-311): for (Mob mob : Dungeon.level.mobs) addMobSprite(mob).
	// addMobSprite links the sprite (Char.sprite back-reference) and the
	// scene keeps the list for placement/afterObserve.
	spriteLevel_ = Dungeon::level;
	for (const spd::Ref<actors::mobs::Mob>& mob : Dungeon::level->mobs) {
		if (mob != nullptr) {
			addMobSprite(mob);
		}
	}

	// Construct CellSelector BEFORE HUD widgets (StatusPane, Toolbar,
	// InventoryPane, tags, MenuPane). PointerEvent is a stack-mode Signal, so
	// listeners registered later run first: this keeps HUD clicks from being
	// stolen by the full-screen cell selector, matching Java GameScene.java
	// (:380 vs :447-533). add(cellSelector_) still runs below after the
	// groups so top-level indices 0..5 stay pinned.
	cellSelector_ = spd::makeRef<CellSelector>(terrainTilemap_);
	cellSelector_->listener = defaultCellListener();
	cellSelector_->enabled = Dungeon::hero->ready_;

	// HUD. Java GameScene.create (:464-533): StatusPane on top, GameLog
	// bottom-left, AttackIndicator bottom-right and the Toolbar along the
	// bottom edge. The debug line below them is the port's leftover
	// placeholder text (no Java counterpart) kept for headless inspection;
	// hidden once StatusPane is attached so it does not overlap the bar.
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

	// Java (:382, :464): uiSize drives the HUD variant. The port keeps the
	// pane at the top of the screen (its layout simplification), but the large
	// variant now follows the setting, so the large BuffIndicator (and its
	// large_buffs.png BuffIcons) is the one a desktop run builds.
	const int uiSize = SPDSettings::interfaceSize();

	statusPane_ = spd::makeRef<ui::StatusPane>(uiSize > 0);
	statusPane_->camera_ = uiCamera.get();
	statusPane_->setRect(0, 0, uiW, 0);
	uiGroup->add(statusPane_);
	bossHealthBar_ = ui::BossHealthBar::create();
	bossHealthBar_->camera_ = uiCamera.get();
	bossHealthBar_->setPos((uiW - bossHealthBar_->width()) / 2.0f,
	                       landscape() ? 7.0f : 26.0f);
	uiGroup->add(bossHealthBar_);
	hudText_->visible = false;

	toolbar_ = ui::Toolbar::create();
	toolbar_->camera_ = uiCamera.get();
	uiGroup->add(toolbar_);

	// Java (:524-533): the full-size interface gets the inventory pane docked
	// bottom-right, with the toolbar sitting on top of it.
	if (uiSize == 2) {
		inventory = ui::InventoryPane::create();
		inventory->camera_ = uiCamera.get();
		inventory->setPos(uiW - inventory->width(),
		                  uiH - inventory->height());
		uiGroup->add(inventory);
		toolbar_->setRect(0, uiH - toolbar_->height() - inventory->height(),
		                  uiW, toolbar_->height());
	} else {
		toolbar_->setRect(0, uiH - toolbar_->height(), uiW,
		                  toolbar_->height());
	}

	gameLog_ = spd::makeRef<ui::GameLog>();
	gameLog_->camera_ = uiCamera.get();
	uiGroup->add(gameLog_);

	attackIndicator_ = ui::AttackIndicator::create();
	attackIndicator_->camera_ = uiCamera.get();
	uiGroup->add(attackIndicator_);

	// Java (:495-509): the other three tags; layoutTags() stacks all four.
	lootIndicator_ = ui::LootIndicator::create();
	lootIndicator_->camera_ = uiCamera.get();
	uiGroup->add(lootIndicator_);

	actionIndicator_ = ui::ActionIndicator::create();
	actionIndicator_->camera_ = uiCamera.get();
	uiGroup->add(actionIndicator_);

	resumeIndicator_ = ui::ResumeIndicator::create();
	resumeIndicator_->camera_ = uiCamera.get();
	uiGroup->add(resumeIndicator_);

	// Initial tag placement (Java lays them out from update()).
	layoutTags();

	// Java :334-337: attach the blob emitters now that the gases group exists.
	for (const spd::Ref<actors::blobs::Blob>& blob :
	     Dungeon::level->blobs.values()) {
		if (blob != nullptr) {
			blob->emitter = nullptr;
			addBlobSprite(blob);
		}
	}

	// FloatingText::show asks GameScene::status() for a pooled text; install
	// the provider for the lifetime of this scene (cleared in destroy()).
	effects::FloatingText::setProvider(&GameScene::status);

	// Add the cell selector constructed above (see the listener-order comment
	// before StatusPane).
	add(cellSelector_);

	// Java (:442-450): screentop = largeInsetTop (0); on mobile UI the top
	// pixel is clipped. menu = new MenuPane(); menu.camera = uiCamera;
	// menu.setPos( menuBarMaxLeft, screentop ); add( menu ). The safe insets
	// are 0 in the HAL, so menuBarMaxLeft is the right edge minus WIDTH.
	//
	// Created after the CellSelector on purpose: KeyEvent is a stack-mode
	// Signal (newest listener first), and Java constructs the CellSelector
	// (:380) before the MenuPane (:447). A Window shown later is always in
	// front of both, so it consumes BACK first; with no window the menu's BACK
	// button opens WndGame before the scene's onBackPressed() fallback. See
	// GameScene.h.
	menu = ui::MenuPane::create();
	menu->camera_ = uiCamera.get();
	menu->setPos(uiW - static_cast<float>(ui::MenuPane::WIDTH),
	             uiSize == 0 ? -1.0f : 0.0f);
	uiGroup->add(menu);

	// Java gets the scheduler seeded by Dungeon::switchLevel before the scene
	// boots. The port's newGame path does not go through switchLevel, so the
	// live scene seeds it here; Actor::init() is idempotent for actors already
	// scheduled. The hero-alive seam is what Java reads directly (:315).
	actors::Actor::setHeroAliveCheck(&heroAlive);
	actors::Actor::init();
	// Java: Actor.fixTime() shifts TargetedCell.cells with the scheduler
	// (Actor.java:196). The port's seam defaults to a no-op; the live scene
	// installs the real static for as long as it exists.
	actors::Actor::setTargetedCellFixTime(&effects::TargetedCell::fixTime);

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

	// Java (:608-728): arrival log lines, unspent talent reminder, floor
	// feeling/landmark notes, and champion enemy warning.
	if (InterlevelScene::mode != InterlevelScene::Mode::NONE) {
		if (Dungeon::depth == Statistics::deepestFloor &&
		    (InterlevelScene::mode == InterlevelScene::Mode::DESCEND ||
		     InterlevelScene::mode == InterlevelScene::Mode::FALL)) {
			utils::GLog::h(messages::Messages::get(&kGameSceneMessages,
			                                      "descend", Dungeon::depth));
			watabou::noosa::Sample::instance().play(Assets::Sounds::DESCEND);
		} else if (InterlevelScene::mode == InterlevelScene::Mode::RESET) {
			utils::GLog::h(
			    messages::Messages::get(&kGameSceneMessages, "warp"));
		} else if (InterlevelScene::mode == InterlevelScene::Mode::RESURRECT) {
			utils::GLog::h(messages::Messages::get(&kGameSceneMessages,
			                                      "resurrect", Dungeon::depth));
		} else {
			utils::GLog::h(messages::Messages::get(&kGameSceneMessages,
			                                      "return", Dungeon::depth));
		}

		if (Dungeon::hero != nullptr) {
			bool unspentTalents = false;
			for (int32_t i = 1;
			     i <= static_cast<int32_t>(Dungeon::hero->talents.size());
			     ++i) {
				if (Dungeon::hero->talentPointsAvailable(i) > 0) {
					unspentTalents = true;
					break;
				}
			}
			if (unspentTalents) {
				static const messages::MessageClass kHeroMessages{
					"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero",
					nullptr};
				utils::GLog::newLine();
				utils::GLog::w(
				    messages::Messages::get(&kHeroMessages, "unspent"));
				ui::StatusPane::talentBlink = 10.0f;
				windows::WndHero::lastIdx = 1;
			}
		}

		if (Dungeon::level != nullptr) {
			const levels::Level::Feeling feeling = Dungeon::level->feeling;
			if (feeling != levels::Level::Feeling::NONE) {
				utils::GLog::w(levels::Level::feelingDesc(feeling));
			}
			if (journal::Notes::isLoaded()) {
				switch (feeling) {
					case levels::Level::Feeling::CHASM:
						journal::Notes::add(
						    journal::Notes::Landmark::CHASM_FLOOR);
						break;
					case levels::Level::Feeling::WATER:
						journal::Notes::add(
						    journal::Notes::Landmark::WATER_FLOOR);
						break;
					case levels::Level::Feeling::GRASS:
						journal::Notes::add(
						    journal::Notes::Landmark::GRASS_FLOOR);
						break;
					case levels::Level::Feeling::DARK:
						journal::Notes::add(
						    journal::Notes::Landmark::DARK_FLOOR);
						break;
					case levels::Level::Feeling::LARGE:
						journal::Notes::add(
						    journal::Notes::Landmark::LARGE_FLOOR);
						break;
					case levels::Level::Feeling::TRAPS:
						journal::Notes::add(
						    journal::Notes::Landmark::TRAPS_FLOOR);
						break;
					case levels::Level::Feeling::SECRETS:
						journal::Notes::add(
						    journal::Notes::Landmark::SECRETS_FLOOR);
						break;
					default:
						break;
				}
			}

			static const messages::MessageClass kChampionEnemyMessages{
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"ChampionEnemy",
				nullptr};
			for (const spd::Ref<actors::mobs::Mob>& mob :
			     Dungeon::level->mobs) {
				if (mob != nullptr &&
				    mob->buff("com.shatteredpixel.shatteredpixeldungeon.actors."
				              "buffs.ChampionEnemy") != nullptr) {
					utils::GLog::w(messages::Messages::get(
					    &kChampionEnemyMessages, "warn"));
				}
			}
		}

		InterlevelScene::mode = InterlevelScene::Mode::NONE;
	}

	// Java (:730-746): tutorial hint on a fresh intro run. Deliberately leaves
	// toolbar_, statusPane_, and inventory visible so the HUD remains usable
	// immediately.
	if (SPDSettings::intro()) {
		if (journal::Document::isPageFound(
		        journal::Document::ADVENTURERS_GUIDE,
		        spd::String(journal::Document::GUIDE_INTRO))) {
			GameScene::flashForDocument(journal::Document::ADVENTURERS_GUIDE,
			                            journal::Document::GUIDE_INTRO);
		} else if (SPDSettings::interfaceSize() == 0) {
			ui::GameLog::wipe();
			utils::GLog::p(messages::Messages::get(&kGameSceneMessages,
			                                      "tutorial_move_mobile"));
		} else {
			ui::GameLog::wipe();
			utils::GLog::p(messages::Messages::get(&kGameSceneMessages,
			                                      "tutorial_move_desktop"));
		}
	}

	// Java (:760): the inventory pane remembers whether it was shown.
	if (!invVisible) toggleInvPane();

	fadeIn();

	// Java (:763-777): re-show WndResurrect if needed, otherwise end the run
	// on the game-over screen when the loaded hero is dead.
	if (Dungeon::hero != nullptr && !Dungeon::hero->isAlive()) {
		// Java iterates belongings.getAllItems(Ankh.class) and keeps the last
		// unblessed one. Belongings has no getAllItems in the port; getItem
		// returns the first matching item, so one Ankh behaves exactly like
		// Java and several Ankhs are a documented seam.
		spd::Ref<items::Ankh> ankh;
		const spd::Ref<items::Item> found = Dungeon::hero->belongings.getItem(
			"com.shatteredpixel.shatteredpixeldungeon.items.Ankh");
		if (found != nullptr &&
		    !static_cast<items::Ankh*>(found.get())->isBlessed()) {
			ankh = std::static_pointer_cast<items::Ankh>(found);
		}
		if (ankh != nullptr &&
		    GamesInProgress::gameExists(GamesInProgress::curSlot)) {
			add(spd::makeRef<windows::WndResurrect>(ankh));
		} else {
			gameOver();
		}
	}
}

// Java (:851-946). Ported: the item-display refresh, the guard, the map/hero
// refresh, the actor loop (single-threaded pump instead of the actor thread),
// the tag strip and the cell selector's enabled flag. Queued destruction is a
// UI seam.
void GameScene::update() {
	// Java (:852): lastOffset = null; -- the window offset only survives the
	// frame in which a window was erased.
	lastOffset.reset();

	// Java (:854-861): refresh the item displays requested since the last
	// frame. Consumed before the hero guard, exactly like Java.
	if (updateItemDisplays) {
		updateItemDisplays = false;
		ui::QuickSlotButton::refresh();
		ui::InventoryPane::refresh();
		if (actionIsCharger()) {
			// Champion weapon swap uses items, needs refreshing whenever item
			// displays are updated.
			ui::ActionIndicator::refresh();
		}
	}

	if (Dungeon::hero == nullptr || Dungeon::level == nullptr ||
	    scene == nullptr) {
		return;
	}

	PixelScene::update();

	// Java (:872-876): scroll the tiled water layer smoothly.
	if (water_ != nullptr &&
	    !watabou::noosa::particles::Emitter::freezeEmitters) {
		waterOfs_ -= 5.0f * watabou::noosa::Game::elapsed;
		water_->offsetTo(0.0f, waterOfs_);
		waterOfs_ = water_->offsetY();
	}

	// Java throws the whole GameScene away on a level swap. The port keeps
	// it, so the terrain layers are re-mapped for the new level (the sprites
	// are reconciled below by syncMobSprites, which also advances
	// spriteLevel_).
	if (Dungeon::level != nullptr && spriteLevel_ != Dungeon::level) {
		remapTilemaps();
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

	// Java (:908-935): keep the tag strip in step with the indicators. A tag
	// that appears re-lays out immediately; one that disappears waits for the
	// hero to act (tagDisappeared) so the layout does not jump mid-turn.
	const bool attackActive =
	    attackIndicator_ != nullptr && attackIndicator_->active;
	const bool lootVisible = lootIndicator_ != nullptr && lootIndicator_->visible;
	const bool actionVisible =
	    actionIndicator_ != nullptr && actionIndicator_->visible;
	const bool resumeVisible =
	    resumeIndicator_ != nullptr && resumeIndicator_->visible;
	if (updateTags) {
		tagAttack_ = attackActive;
		tagLoot_ = lootVisible;
		tagAction_ = actionVisible;
		tagResume_ = resumeVisible;
		layoutTags();
	} else if (tagAttack_ != attackActive || tagLoot_ != lootVisible ||
	           tagAction_ != actionVisible || tagResume_ != resumeVisible) {
		const bool tagAppearing =
		    (attackActive && !tagAttack_) || (lootVisible && !tagLoot_) ||
		    (actionVisible && !tagAction_) || (resumeVisible && !tagResume_);
		tagAttack_ = attackActive;
		tagLoot_ = lootVisible;
		tagAction_ = actionVisible;
		tagResume_ = resumeVisible;
		if (tagAppearing) {
			layoutTags();
		} else {
			tagDisappeared = true;
		}
	}

	// Java (:938): cellSelector.enable( Dungeon.hero.ready );
	if (cellSelector_ != nullptr) {
		cellSelector_->enable(Dungeon::hero->ready_);
	}
}

// Java: @Override public synchronized void onPause() (:822-831).
void GameScene::onPause() {
	// Java waits up to 500ms for the actor thread when the hero is not ready.
	// The port is single-threaded (Actor::processOne runs inline from
	// update()), so there is no other thread to wait for.
	Dungeon::saveAll();
	if (!Dungeon::saveLoadError.isEmpty()) {
		// Java: catch (IOException e) -> ShatteredPixelDungeon.reportException.
		ShatteredPixelDungeon::reportException(Dungeon::saveLoadError.c_str());
	}
	Badges::saveGlobal();
	journal::Journal::saveGlobal();
}

// Java (:781-797).
void GameScene::destroy() {
	const bool wasActive = scene == this;
	if (wasActive) {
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

	// The heaps/blobs outlive the scene: their non-owning sprite/emitter
	// borrows must not dangle once the groups below are released.
	if (Dungeon::level != nullptr) {
		for (const spd::Ref<items::Heap>& heap :
		     Dungeon::level->heaps.valueList()) {
			if (heap != nullptr) {
				heap->sprite = nullptr;
			}
		}
		for (const spd::Ref<actors::blobs::Blob>& blob :
		     Dungeon::level->blobs.values()) {
			if (blob != nullptr) {
				blob->emitter = nullptr;
			}
		}
	}

	emoicons = nullptr;
	gases = nullptr;
	statuses = nullptr;
	healthIndicators = nullptr;
	spells = nullptr;
	// Drop this group's entries from the non-owning cells index before the
	// group releases the cells (TargetedCell.h). Java's GC keeps them alive
	// after the scene dies and the static table still round-trips them through
	// Level's save; the port's group owns them, so the raw table entries are
	// removed here instead of dangling. A save taken after this point misses
	// them -- the documented deviation in TargetedCell.h.
	if (targetedCells != nullptr) {
		for (int i = 0; i < targetedCells->length; ++i) {
			const spd::Ref<watabou::noosa::Gizmo> member = targetedCells->get(i);
			if (member == nullptr) {
				continue;
			}
			effects::TargetedCell* const cell =
			    static_cast<effects::TargetedCell*>(member.get());
			effects::TargetedCell** const indexed =
			    effects::TargetedCell::cells.find(cell->pos);
			if (indexed != nullptr && *indexed == cell) {
				effects::TargetedCell::cells.remove(cell->pos);
			}
		}
	}
	checkedCells = nullptr;
	targetedCells = nullptr;
	ripples = nullptr;

	// The target health indicator's static instance points into this scene's
	// members. Java's static keeps the last one alive; the port's raw pointer
	// would dangle once the scene is gone (the DungeonTerrainTilemap rule
	// below). Only unregister the one this scene installed.
	if (ui::TargetHealthIndicator::instance == targetHealthIndicator_) {
		ui::TargetHealthIndicator::instance = nullptr;
	}
	targetHealthIndicator_ = nullptr;

	// The floating-text provider is this scene's; with the scene gone
	// FloatingText::show falls back to a no-op like Java's null status().
	// A newer scene may already have installed its own provider.
	if (wasActive) {
		effects::FloatingText::setProvider(nullptr);
		// The scheduler's TargetedCell time shift belongs to this scene; the
		// seam falls back to its no-op default (Actor.cpp).
		actors::Actor::setTargetedCellFixTime(nullptr);
	}

	// Release the recycling pools before the effects group destroys its
	// children, so no emitter outlives the scene that owned it.
	emitterPool_.clear();
	floorEmitterPool_.clear();

	// Releases the pane before its parent group goes away (Java's scene
	// teardown destroys it with the scene); its destructor unregisters the
	// static instance.
	inventory = nullptr;

	// The menu's buttons unregister their key listeners in their destructors;
	// the ui group still owns the pane until PixelScene::destroy().
	menu = nullptr;

	// The terrain layer's static instance points into this scene. Java's
	// static keeps the last instance alive; the port's raw pointer would
	// dangle once the group below releases the tilemap. The CellSelector still
	// holds the tilemap here, so clear the pointer explicitly.
	if (tiles::DungeonTerrainTilemap::instance == terrainTilemap_.get()) {
		tiles::DungeonTerrainTilemap::instance = nullptr;
	}
	terrainTilemap_ = nullptr;
	visualGrid_ = nullptr;
	occlusion_ = nullptr;
	raisedTerrain_ = nullptr;
	wallBlocking_ = nullptr;
	wallsTilemap_ = nullptr;
	customTileVisuals_.clear();
	// TerrainFeaturesTilemap's destructor unregisters its own static instance
	// once the terrain group below releases it.
	terrainFeatures_ = nullptr;
	water_ = nullptr;

	terrain = nullptr;
	heaps = nullptr;
	mobs = nullptr;
	effects = nullptr;
	uiGroup = nullptr;
	heroMarker_ = nullptr;
	hudText_ = nullptr;
	statusPane_ = nullptr;
	bossHealthBar_ = nullptr;
	toolbar_ = nullptr;
	promptToast_ = nullptr;
	gameLog_ = nullptr;
	attackIndicator_ = nullptr;
	lootIndicator_ = nullptr;
	actionIndicator_ = nullptr;
	resumeIndicator_ = nullptr;
	cellSelector_ = nullptr;
	// The groups above are released without Group::destroy(), so the hero
	// sprite's destroy() never runs: clear the hero's back-reference here.
	if (Dungeon::hero != nullptr && heroSprite_ != nullptr &&
	    Dungeon::hero->sprite == heroSprite_.get()) {
		Dungeon::hero->sprite = nullptr;
	}
	heroSprite_ = nullptr;
	fog_ = nullptr;

	// Drop the actor-loop seam installed by create(): later code falls back to
	// Java's "no hero" default until a live scene installs it again.
	actors::Actor::setHeroAliveCheck(nullptr);

	PixelScene::destroy();
}

// Java (:1032-1037): a pending action/selection is cancelled first; otherwise
// Java opens WndGame. The port keeps the shell fallback (the title scene seam)
// because the playable-shell tests pin that destination; WndGame is reachable
// through openGameWindow().
void GameScene::onBackPressed() {
	if (showingWindow()) {
		return;
	}
	if (!cancel() && fallbackSceneFactory_ != nullptr) {
		watabou::noosa::Game::switchScene(fallbackSceneFactory_);
	}
}

// Java's tilemaps share Dungeon.level.map by reference, so its updateMap()
// sees later mutations for free. The port's DungeonTilemap owns a copy, hence
// the sync before every update (see DungeonTilemap::syncMapFromLevel). A full
// re-map also resizes the layer, which is what a level swap needs (Java throws
// the whole scene away there).
void GameScene::remapTilemaps() {
	if (Dungeon::level == nullptr) {
		return;
	}
	const std::vector<int> cells(Dungeon::level->map.begin(),
	                             Dungeon::level->map.end());
	const int width = Dungeon::level->width();
	if (water_ != nullptr) {
		spd::Ref<watabou::noosa::Texture> tex =
		    loadWaterTexture(Dungeon::level->waterTex());
		if (tex != nullptr) {
			tex->wrap(watabou::noosa::Texture::Wrap::REPEAT);
			water_->setTexture(tex);
		}
		water_->size(
		    static_cast<float>(width * TILE_PX),
		    static_cast<float>(Dungeon::level->height() * TILE_PX));
		water_->offsetTo(0.0f, waterOfs_);
	}
	const spd::Ref<tiles::DungeonTilemap> layers[] = {
	    terrainTilemap_, visualGrid_, occlusion_, terrainFeatures_,
	    raisedTerrain_, wallsTilemap_};
	for (const spd::Ref<tiles::DungeonTilemap>& layer : layers) {
		if (layer != nullptr) {
			layer->map(cells, width);
		}
	}
	// WallBlockingTilemap extends Tilemap, not DungeonTilemap: its data holds
	// resolved visual ids, not the level map, so it is not in the list above.
	// A level swap can change the map size; rebuild the grid and let its
	// updateMap() recompute (the updateFog() that follows does the same).
	if (wallBlocking_ != nullptr) {
		wallBlocking_->map(
		    std::vector<int>(static_cast<size_t>(Dungeon::level->length()), 0),
		    width);
	}
	for (const spd::Ref<watabou::noosa::Tilemap>& vis : customTileVisuals_) {
		if (vis != nullptr) {
			vis->updateMap();
		}
	}
}

void GameScene::remapTilemapCell(int cell) {
	if (Dungeon::level == nullptr) {
		return;
	}
	const spd::Ref<tiles::DungeonTilemap> layers[] = {
	    terrainTilemap_, visualGrid_, occlusion_, terrainFeatures_,
	    raisedTerrain_, wallsTilemap_};
	for (const spd::Ref<tiles::DungeonTilemap>& layer : layers) {
		if (layer != nullptr) {
			layer->syncMapFromLevel();
			layer->updateMapCell(cell);
		}
	}
	for (const spd::Ref<watabou::noosa::Tilemap>& vis : customTileVisuals_) {
		if (vis != nullptr) {
			vis->updateMapCell(cell);
		}
	}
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
	// The HeroSprite follows the hero; a moving sprite is left to its own
	// PosTweener (Char::moveSprite started it), otherwise re-place it.
	if (heroSprite_ != nullptr && !heroSprite_->isMoving) {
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

// Java: private void addHeapSprite( Heap heap ) (:1057-1062)
void GameScene::addHeapSprite(const spd::Ref<items::Heap>& heap) {
	if (heap == nullptr || heaps == nullptr) {
		return;
	}
	// Java recycles an ItemSprite from the heaps group; the port's group is
	// homogeneous (only heap sprites are ever added), see acquireTyped.
	const spd::Ref<sprites::ItemSprite> sprite =
		acquireTyped<sprites::ItemSprite>(heaps);
	if (sprite == nullptr) {
		return;
	}
	sprite->revive();
	sprite->link(heap.get());
	heap->sprite = sprite.get();
}

// Java: private void addDiscardedSprite( Heap heap ) (:1064-1069)
void GameScene::addDiscardedSprite(const spd::Ref<items::Heap>& heap) {
	if (heap == nullptr || heaps == nullptr) {
		return;
	}
	// Java recycles a DiscardedItemSprite from the heaps group; the typed
	// recycle only reuses members it created as that exact type (Group.h).
	const spd::Ref<sprites::DiscardedItemSprite> sprite =
		acquireTyped<sprites::DiscardedItemSprite>(heaps);
	if (sprite == nullptr) {
		return;
	}
	sprite->revive();
	sprite->link(heap.get());
	// Java: heaps.add( heap.sprite ) -- acquireTyped already added a fresh
	// sprite and a recycled one is still a child of the group.
	heap->sprite = sprite.get();
}

// Java: private void addBlobSprite( final Blob gas ) (:1071-1075)
void GameScene::addBlobSprite(const spd::Ref<actors::blobs::Blob>& gas) {
	if (gas == nullptr || gases == nullptr) {
		return;
	}
	if (gas->emitter == nullptr) {
		// The BlobEmitter constructor calls gas.use(this), which stores the
		// non-owning back-pointer on the blob (Blob.cpp).
		gases->add(spd::makeRef<effects::BlobEmitter>(gas.get()));
	}
}

// Java: private synchronized void addMobSprite( Mob mob ) (:1077-1083).
// keepWhenAbsent is port-only: addSprite(Mob) pins the entry so the reconcile
// pass in syncMobSprites() keeps it while the mob is away from level.mobs.
void GameScene::addMobSprite(const spd::Ref<actors::mobs::Mob>& mob,
                             bool keepWhenAbsent) {
	if (mob == nullptr) {
		return;
	}
	for (MobSpriteEntry& entry : mobSprites_) {
		if (entry.mob == mob) {
			if (keepWhenAbsent) {
				entry.keepWhenAbsent = true;
			}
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
	// Java: sprite.link( mob ). Sets the Char.sprite back-reference and runs
	// updateSpriteState() (Char::move()/moveSprite() now honour it).
	sprite->link(*mob);
	mobSprites_.push_back(MobSpriteEntry{mob, sprite, keepWhenAbsent});

	// Java: sortMobSprites();
	sortMobSpritesInScene();
}

// Reconciles mobSprites_ with Dungeon.level.mobs: new mobs get a sprite, dead
// or departed ones are dropped -- except an entry pinned by addSprite(Mob),
// which stays while its mob is alive but off the level (see MobSpriteEntry).
// Java does this from GameScene.add(Mob) and Char.die/Mob.destroy; the port
// polls once per frame instead.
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
		MobSpriteEntry& entry = mobSprites_[i];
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
			// Java: Char.die -> sprite.die(). Char::die already forwards to the
			// sprite when the back-reference exists; only a mob killed by a
			// plain HP write still needs the death visual (isDying() keeps a
			// subclass die() from running twice). Drop both raw links so the
			// fading sprite can never touch a destroyed mob.
			if (sprite != nullptr) {
				if (!sprite->isDying()) {
					sprite->die();
				}
				sprite->ch = nullptr;
			}
			static_cast<actors::Char&>(*mob).sprite = nullptr;
			if (ui::TargetHealthIndicator::instance != nullptr &&
			    ui::TargetHealthIndicator::instance->target() == mob) {
				ui::TargetHealthIndicator::instance->target(nullptr);
			}
			if (ui::QuickSlotButton::lastTarget == mob) {
				ui::QuickSlotButton::lastTarget = nullptr;
			}
			if (ui::InventoryPane::lastTarget == mob) {
				ui::InventoryPane::lastTarget = nullptr;
			}
			ui::AttackIndicator::clearTarget(mob);
			mobSprites_.erase(mobSprites_.begin() +
			                  static_cast<std::ptrdiff_t>(i));
		} else if (!present) {
			// A sprite added by addSprite(Mob) belongs to a mob that left
			// level.mobs on purpose while staying alive (a downed,
			// life-linked Ghoul: die() removes it, beingLifeLinked keeps it
			// alive). Java's addMobSprite never removes such a sprite, so the
			// reconcile keeps it until the mob is back on the level (the pin
			// clears below) or dies (the branch above).
			if (entry.keepWhenAbsent && mob != nullptr) {
				++i;
				continue;
			}
			// Departed while alive (teleport, level change): both links die
			// with the sprite. killAndErase() does not call destroy(), so the
			// back-references are cleared here.
			if (entry.mob != nullptr) {
				static_cast<actors::Char&>(*entry.mob).sprite = nullptr;
			}
			if (sprite != nullptr) {
				sprite->ch = nullptr;
				sprite->killAndErase();
			}
			if (mob != nullptr) {
				if (ui::TargetHealthIndicator::instance != nullptr &&
				    ui::TargetHealthIndicator::instance->target() == mob) {
					ui::TargetHealthIndicator::instance->target(nullptr);
				}
				if (ui::QuickSlotButton::lastTarget == mob) {
					ui::QuickSlotButton::lastTarget = nullptr;
				}
				if (ui::InventoryPane::lastTarget == mob) {
					ui::InventoryPane::lastTarget = nullptr;
				}
				ui::AttackIndicator::clearTarget(mob);
			}
			mobSprites_.erase(mobSprites_.begin() +
			                  static_cast<std::ptrdiff_t>(i));
		} else {
			// Back on the level (the life-linked Ghoul revived): the pin has
			// done its job and normal tracking resumes.
			entry.keepWhenAbsent = false;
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

// Follows the mobs: a sprite that is not tweening is re-placed on its mob
// (teleports and instant moves); a moving sprite is left to its PosTweener,
// which Char::moveSprite started.
void GameScene::updateMobSprites() {
	for (const MobSpriteEntry& entry : mobSprites_) {
		if (entry.mob == nullptr || entry.sprite == nullptr) {
			continue;
		}
		if (!entry.sprite->isMoving) {
			entry.sprite->place(entry.mob->pos);
		}
	}
}

// Java: public static void sortMobSprites() (:1086-1104). The port's work is
// the instance pass below; this wrapper is Java's `if (scene != null)`.
void GameScene::sortMobSprites() {
	if (scene != nullptr) {
		scene->sortMobSpritesInScene();
	}
}

// The instance half of Java's static sortMobSprites(). Java's comparator
// checks `instanceof Visual`; without RTTI the port relies on this group only
// holding Visual members (hero marker, hero sprite, char sprites).
void GameScene::sortMobSpritesInScene() {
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
		// Both raw links must die before the sprite does (killAndErase() does
		// not call destroy(), and the vector's Ref is the last owner).
		if (entry.mob != nullptr) {
			static_cast<actors::Char&>(*entry.mob).sprite = nullptr;
		}
		entry.sprite->ch = nullptr;
		entry.sprite->killAndErase();
	}
	mobSprites_.clear();
}

namespace {

// Java's anonymous Tweener in GameScene.endIntro() (:1309-1328): the first
// half hides the HUD, the second half fades the toolbar and inventory in.
class IntroTweener : public watabou::noosa::tweeners::Tweener {
public:
	IntroTweener(GameScene* scene, spd::Ref<ui::StatusPane> status,
	             spd::Ref<ui::Toolbar> toolbar,
	             spd::Ref<ui::InventoryPane> inventory)
	    : Tweener(scene, 2.0f),
	      status_(std::move(status)),
	      toolbar_(std::move(toolbar)),
	      inventory_(std::move(inventory)) {}

protected:
	void updateValues(float progress) override {
		if (progress <= 0.5f) {
			if (status_ != nullptr) {
				status_->alpha(2 * progress);
				status_->visible = status_->active = true;
			}
			if (toolbar_ != nullptr) {
				toolbar_->visible = toolbar_->active = false;
			}
			if (inventory_ != nullptr) {
				inventory_->visible = inventory_->active = false;
			}
		} else {
			if (status_ != nullptr) {
				status_->alpha(1.0f);
				status_->visible = status_->active = true;
			}
			if (toolbar_ != nullptr) {
				toolbar_->alpha((progress - 0.5f) * 2);
				toolbar_->visible = toolbar_->active = true;
			}
			if (inventory_ != nullptr) {
				inventory_->visible = inventory_->active = true;
				inventory_->alpha((progress - 0.5f) * 2);
			}
		}
	}

private:
	spd::Ref<ui::StatusPane> status_;
	spd::Ref<ui::Toolbar> toolbar_;
	spd::Ref<ui::InventoryPane> inventory_;
};

}  // namespace

// Java: public static void endIntro() (:1306-1346).
void GameScene::endIntro() {
	if (scene == nullptr) {
		return;
	}
	SPDSettings::intro(false);
	scene->add(spd::makeRef<IntroTweener>(scene, scene->statusPane_,
	                                     scene->toolbar_, scene->inventory));

	ui::GameLog::wipe();
	if (SPDSettings::interfaceSize() == 0) {
		utils::GLog::p(messages::Messages::get(&kGameSceneMessages,
		                                      "tutorial_ui_mobile"));
	} else {
		utils::GLog::p(messages::Messages::get(
		    &kGameSceneMessages, "tutorial_ui_desktop",
		    watabou::input::KeyBindings::getKeyName(
		        watabou::input::KeyBindings::getFirstKeyForAction(
		            SPDAction::HERO_INFO(),
		            watabou::input::ControllerHandler::
		                isControllerConnected())),
		    watabou::input::KeyBindings::getKeyName(
		        watabou::input::KeyBindings::getFirstKeyForAction(
		            SPDAction::INVENTORY(),
		            watabou::input::ControllerHandler::
		                isControllerConnected()))));
	}

	// clear hidden doors, it's floor 1 so there are only the entrance ones
	if (Dungeon::level != nullptr) {
		for (int i = 0; i < Dungeon::level->length(); ++i) {
			if (Dungeon::level->map[static_cast<size_t>(i)] ==
			    levels::Terrain::SECRET_DOOR) {
				Dungeon::level->discover(i);
				updateMap(i);
			}
		}
	}
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
