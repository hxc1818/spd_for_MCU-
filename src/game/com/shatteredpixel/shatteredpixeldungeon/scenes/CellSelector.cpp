// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.CellSelector (SPN v4.0.3),
// implementation. CellSelector.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using watabou::input::GameAction;
using watabou::input::PointerEvent;

// Java: Math.round( float ) -- floor( x + 0.5 ), NOT std::lround (which
// rounds halves away from zero and differs for negative values).
int javaRound(float value) {
	return static_cast<int>(std::floor(value + 0.5f));
}

// Java: GameScene.interfaceBlockingHero() (GameScene.java:1450-1460).
// The window check is the representable part; the inventory pane is not
// ported, so its isSelecting() branch is omitted.
bool interfaceBlockingHero() {
	if (GameScene::scene == nullptr) return false;
	if (GameScene::showingWindow()) return true;
	return false;
}

// Java: GameScene.cancelCellSelector() (GameScene.java:1627-1635). GameScene
// does not own a CellSelector in this port, so there is no selector (and no
// defaultCellListener) to cancel; the documented answer is false.
bool cancelCellSelector() {
	return false;
}

// Java: GameScene.cancel() (GameScene.java:1692-1704), the part that exists.
// The hero-action reset is real; the selector branch is cancelCellSelector().
bool gameSceneCancel(CellSelector& selector) {
	selector.resetKeyHold();
	if (Dungeon::hero != nullptr &&
	    (Dungeon::hero->curAction != nullptr || Dungeon::hero->resting)) {
		Dungeon::hero->curAction = nullptr;
		Dungeon::hero->resting = false;
		return true;
	}
	return cancelCellSelector();
}

// Java: Dungeon.hero.handle( cell ) (Hero.java:1932-2020). Hero::handle is not
// ported (Hero.h: UI input; tests set curAction directly), so the move is not
// applied. The first ignored cell is logged once; the caller keeps Java's
// bookkeeping around the call.
bool requestHeroMove(actors::hero::Hero& hero, int32_t cell) {
	static bool logged = false;
	if (!logged) {
		logged = true;
		spd::javaLog(
		    "CellSelector: Hero::handle(%d) is not ported; cell input ignored",
		    cell);
	}
	(void)hero;
	return false;
}

}  // namespace

// Java: private Signal.Listener<KeyEvent> keyListener (:275-351).
class CellSelector::KeyListener : public watabou::input::KeyEvent::Listener {
public:
	explicit KeyListener(CellSelector* owner) : owner_(owner) {}

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& event) override;

private:
	CellSelector* owner_;
};

// Java: public CellSelector( DungeonTilemap map ) (:54-62).
CellSelector::CellSelector(spd::Ref<tiles::DungeonTilemap> map)
    : ScrollArea(std::static_pointer_cast<watabou::noosa::Visual>(map)) {
	// Java: camera = map.camera();
	camera_ = map->camera();
	// Java would NPE on a detached tilemap; the port falls back to the main
	// camera so a selector can be built before the map joins a scene.
	if (camera_ == nullptr) camera_ = watabou::noosa::Camera::main.get();

	// Java: dragThreshold = PixelScene.defaultZoom * DungeonTilemap.SIZE / 2;
	dragThreshold =
	    PixelScene::defaultZoom * static_cast<float>(tiles::DungeonTilemap::SIZE) / 2.0f;

	// Java: mouseZoom = camera.zoom;
	mouseZoom = camera_ != nullptr ? camera_->zoom : PixelScene::defaultZoom;

	// Java: KeyEvent.addKeyListener( keyListener );
	keyListener_ = spd::makeRef<KeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(keyListener_);
}

// Java: @Override protected void onScroll( ScrollEvent event ) (:66-76).
void CellSelector::onScroll(
    const spd::Ref<watabou::input::ScrollEvent>& event) {
	float diff = event->amount / 10.0f;

	// scale zoom difference so zooming is consistent
	diff /= ((camera_->zoom + 1) / camera_->zoom) - 1;
	diff = std::min(1.0f, diff);
	mouseZoom = watabou::utils::GameMath::gate(PixelScene::minZoom,
	                                          mouseZoom - diff,
	                                          PixelScene::maxZoom);

	zoom(static_cast<float>(javaRound(mouseZoom)));
}

// Java: @Override protected void onClick( PointerEvent event ) (:78-127).
void CellSelector::onClick(const spd::Ref<PointerEvent>& event) {
	if (dragging) {
		dragging = false;
		return;
	}

	const watabou::utils::PointF p = watabou::noosa::Camera::main->screenToCamera(
	    static_cast<int>(event->current.x),
	    static_cast<int>(event->current.y));

	// Prioritizes a sprite if it and a tile overlap, so long as that sprite
	// isn't more than 4 pixels into another tile.

	// hero first
	if (Dungeon::hero != nullptr && Dungeon::hero->sprite != nullptr &&
	    Dungeon::hero->sprite->overlapsPoint(p.x, p.y)) {
		const watabou::utils::PointF c =
		    tiles::DungeonTilemap::tileCenterToWorld(Dungeon::hero->pos);
		if (std::fabs(p.x - c.x) <= 12 && std::fabs(p.y - c.y) <= 12) {
			select(Dungeon::hero->pos, event->button);
			return;
		}
	}

	if (Dungeon::level != nullptr) {
		// then mobs. Java iterates the snapshot as Char; going through the
		// Char base reads the `sprite` FIELD, not Mob::sprite() (a refusal).
		const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobList =
		    Dungeon::level->mobs.toArray();
		for (const spd::Ref<actors::mobs::Mob>& mobRef : mobList) {
			actors::Char* mob = mobRef.get();
			if (mob != nullptr && mob->sprite != nullptr &&
			    mob->sprite->overlapsPoint(p.x, p.y)) {
				const watabou::utils::PointF c =
				    tiles::DungeonTilemap::tileCenterToWorld(mob->pos);
				if (std::fabs(p.x - c.x) <= 12 && std::fabs(p.y - c.y) <= 12) {
					select(mob->pos, event->button);
					return;
				}
			}
		}

		// then heaps
		const spd::ArrayList<spd::Ref<items::Heap>> heaps =
		    Dungeon::level->heaps.valueList();
		for (const spd::Ref<items::Heap>& heap : heaps) {
			if (heap != nullptr && heap->sprite != nullptr &&
			    heap->sprite->overlapsPoint(p.x, p.y)) {
				const watabou::utils::PointF c =
				    tiles::DungeonTilemap::tileCenterToWorld(heap->pos);
				if (std::fabs(p.x - c.x) <= 12 && std::fabs(p.y - c.y) <= 12) {
					select(heap->pos, event->button);
					return;
				}
			}
		}
	}

	// target is always the DungeonTilemap passed to the constructor.
	auto* map = static_cast<tiles::DungeonTilemap*>(target);
	select(map->screenToTile(static_cast<int>(event->current.x),
	                         static_cast<int>(event->current.y), true),
	       event->button);
}

// Java: private float zoom( float value ) (:129-150).
float CellSelector::zoom(float value) {
	value = watabou::utils::GameMath::gate(PixelScene::minZoom, value,
	                                      PixelScene::maxZoom);
	SPDSettings::zoom(static_cast<int>(value - PixelScene::defaultZoom));
	// Java: camera.zoom( value ); -- the field keeps the Java name, the
	// method is zoomTo in the port.
	camera_->zoomTo(value);

	// Resets char and item sprite positions with the new camera zoom.
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		actors::Char* c = actor->asChar();
		if (c != nullptr && c->sprite != nullptr && !c->sprite->isMoving) {
			watabou::utils::PointF pt = c->sprite->worldToCamera(c->pos);
			c->sprite->point(pt);
		}
	}
	if (Dungeon::level != nullptr) {
		const spd::ArrayList<spd::Ref<items::Heap>> heaps =
		    Dungeon::level->heaps.valueList();
		for (const spd::Ref<items::Heap>& heap : heaps) {
			if (heap != nullptr && heap->sprite != nullptr) {
				watabou::utils::PointF pt =
				    heap->sprite->worldToCamera(heap->pos);
				heap->sprite->point(pt);
			}
		}
	}

	return value;
}

// Java: public void select( int cell, int button ) (:152-171).
void CellSelector::select(int32_t cell, int button) {
	// Java dereferences Dungeon.hero directly (NPE without one); the port
	// guards the headless state.
	if (enabled && Dungeon::hero != nullptr && Dungeon::hero->ready_ &&
	    !interfaceBlockingHero() && listener != nullptr && cell != -1) {
		switch (button) {
		case PointerEvent::RIGHT:
			listener->onRightClick(cell);
			break;
		default:
			listener->onSelect(cell);
			break;
		}
		GameScene::ready();
	} else {
		gameSceneCancel(*this);
	}
}

// Java: @Override protected void onPointerDown( PointerEvent event )
// (:178-199).
void CellSelector::onPointerDown(const spd::Ref<PointerEvent>& event) {
	camera_->edgeScroll.set(-1);
	if (event != curEvent && another == nullptr) {
		if (curEvent != nullptr && curEvent->type == PointerEvent::Type::UP) {
			curEvent = event;
			onPointerDown(event);
			return;
		}

		pinching = true;

		another = event;
		startSpan = watabou::utils::PointF::distance(curEvent->current,
		                                            another->current);
		startZoom = camera_->zoom;

		dragging = false;
	} else if (event != curEvent) {
		reset();
	}
}

// Java: @Override protected void onPointerUp( PointerEvent event )
// (:201-217).
void CellSelector::onPointerUp(const spd::Ref<PointerEvent>& event) {
	camera_->edgeScroll.set(1);
	if (pinching && (event == curEvent || event == another)) {
		pinching = false;

		zoom(static_cast<float>(javaRound(camera_->zoom)));

		dragging = true;
		if (event == curEvent) {
			curEvent = another;
		}
		another = nullptr;
		if (curEvent != nullptr) lastPos.set(curEvent->current);
	}
}

// Java: @Override protected void onDrag( PointerEvent event ) (:222-247).
void CellSelector::onDrag(const spd::Ref<PointerEvent>& event) {
	if (pinching) {
		const float curSpan = watabou::utils::PointF::distance(
		    curEvent->current, another->current);
		// Java's float % is the remainder, std::fmod in C++.
		const float zoomLevel = (startZoom * curSpan / startSpan);
		camera_->zoomTo(watabou::utils::GameMath::gate(
		    PixelScene::minZoom, zoomLevel - std::fmod(zoomLevel, 0.1f),
		    PixelScene::maxZoom));
	} else {
		if (!dragging &&
		    watabou::utils::PointF::distance(event->current, event->start) >
		        dragThreshold) {
			dragging = true;
			lastPos.set(event->current);
		} else if (dragging) {
			watabou::utils::PointF diff =
			    watabou::utils::PointF::diff(lastPos, event->current);
			camera_->shift(diff.invScale(camera_->zoom));
			lastPos.set(event->current);
		}
	}
}

// Java: private static float initialDelay() (:258-273).
float CellSelector::initialDelay() {
	switch (SPDSettings::movementHoldSensitivity()) {
	case 0:
		return std::numeric_limits<float>::infinity();
	case 1:
		return 0.13f;
	case 2:
		return 0.09f;
	case 3:
	default:
		return 0.06f;
	case 4:
		return 0.03f;
	}
}

// Java: the anonymous keyListener's onSignal (:275-351).
bool CellSelector::KeyListener::onSignal(
    const spd::Ref<watabou::input::KeyEvent>& event) {
	const GameAction action =
	    watabou::input::KeyBindings::getActionForKey(*event);
	if (!event->pressed) {
		if (action == SPDAction::ZOOM_IN()) {
			owner_->zoom(owner_->camera_->zoom + 1);
			owner_->mouseZoom = owner_->camera_->zoom;
			return true;
		} else if (action == SPDAction::ZOOM_OUT()) {
			owner_->zoom(owner_->camera_->zoom - 1);
			owner_->mouseZoom = owner_->camera_->zoom;
			return true;
		}

		if (owner_->heldAction1 != SPDAction::NONE() &&
		    owner_->heldAction1 == action) {
			owner_->heldAction1 = SPDAction::NONE();
			if (owner_->heldAction2 != SPDAction::NONE()) {
				owner_->heldAction1 = owner_->heldAction2;
				owner_->heldAction2 = SPDAction::NONE();
				if (owner_->heldAction3 != SPDAction::NONE()) {
					owner_->heldAction2 = owner_->heldAction3;
					owner_->heldAction3 = SPDAction::NONE();
				}
			}
		} else if (owner_->heldAction2 != SPDAction::NONE() &&
		           owner_->heldAction2 == action) {
			owner_->heldAction2 = SPDAction::NONE();
			if (owner_->heldAction3 != SPDAction::NONE()) {
				owner_->heldAction2 = owner_->heldAction3;
				owner_->heldAction3 = SPDAction::NONE();
			}
		} else if (owner_->heldAction3 != SPDAction::NONE() &&
		           owner_->heldAction3 == action) {
			owner_->heldAction3 = SPDAction::NONE();
		}

		// move from the action immediately if it was being delayed
		// and another key wasn't recently released
		if (owner_->heldDelay > 0.0f && !owner_->delayingForRelease) {
			owner_->heldDelay = 0.0f;
			owner_->moveFromActions({action, owner_->heldAction1,
			                         owner_->heldAction2});
		}

		if (owner_->heldAction1 == GameAction::none() &&
		    owner_->heldAction2 == GameAction::none()) {
			owner_->resetKeyHold();
			return true;
		} else {
			owner_->delayingForRelease = true;
			// in case more keys are being released
			owner_->heldDelay = initialDelay();
		}
	} else if (!owner_->directionFromAction(action).isZero()) {
		if (Dungeon::hero != nullptr) {
			Dungeon::hero->resting = false;
		}
		owner_->lastCellMoved = -1;
		if (owner_->heldAction1 == SPDAction::NONE()) {
			owner_->heldAction1 = action;
			owner_->heldDelay = initialDelay();
			owner_->delayingForRelease = false;
		} else if (owner_->heldAction2 == SPDAction::NONE()) {
			owner_->heldAction2 = action;
		} else {
			owner_->heldAction3 = action;
		}

		return true;
	} else if (Dungeon::hero != nullptr && Dungeon::hero->resting) {
		Dungeon::hero->resting = false;
		return true;
	}

	return false;
}

// Java: @Override public void update() (:355-390).
void CellSelector::update() {
	ScrollArea::update();

	const GameAction newLeftStick =
	    actionFromStick(watabou::input::ControllerHandler::leftStickPosition.x,
	                    watabou::input::ControllerHandler::leftStickPosition.y);

	// skip logic here if there's no input, or if input is blocked
	if ((newLeftStick == leftStickAction &&
	     leftStickAction == SPDAction::NONE() &&
	     heldAction1 == SPDAction::NONE()) ||
	    interfaceBlockingHero()) {
		return;
	}

	if (newLeftStick != leftStickAction) {
		if (leftStickAction == SPDAction::NONE()) {
			heldDelay = initialDelay();
			if (Dungeon::hero != nullptr) Dungeon::hero->resting = false;
		} else if (newLeftStick == SPDAction::NONE() && heldDelay > 0.0f) {
			heldDelay = 0.0f;
			moveFromActions({leftStickAction});
		}
		leftStickAction = newLeftStick;
	}

	if (heldDelay > 0) {
		heldDelay -= watabou::noosa::Game::elapsed;
	}

	if (heldAction1 == SPDAction::NONE() &&
	    leftStickAction == SPDAction::NONE()) {
		lastCellMoved = -1;
	} else if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		processKeyHold();
	}
}

// Java: private boolean moveFromActions( GameAction... actions ) (:395-424).
bool CellSelector::moveFromActions(
    std::initializer_list<GameAction> actions) {
	if (Dungeon::hero == nullptr || !Dungeon::hero->ready_) {
		return false;
	}

	if (cancelCellSelector()) {
		return false;
	}

	watabou::utils::Point direction;
	for (const GameAction& action : actions) {
		watabou::utils::Point d = directionFromAction(action);
		direction.offset(d);
	}
	int cell = Dungeon::hero->pos;
	// clamp to adjacent values (-1 to +1)
	cell += static_cast<int>(watabou::utils::GameMath::gate(
	    -1.0f, static_cast<float>(direction.x), 1.0f));
	cell += static_cast<int>(watabou::utils::GameMath::gate(
	             -1.0f, static_cast<float>(direction.y), 1.0f)) *
	        (Dungeon::level != nullptr ? Dungeon::level->width() : 1);

	if (cell != Dungeon::hero->pos && cell != lastCellMoved) {
		lastCellMoved = cell;
		if (requestHeroMove(*Dungeon::hero, cell)) {
			Dungeon::hero->next();
		}
		return true;
	} else {
		return false;
	}
}

// Java: private Point directionFromAction( GameAction action ) (:426-436).
watabou::utils::Point CellSelector::directionFromAction(GameAction action) {
	if (action == SPDAction::N()) return watabou::utils::Point(0, -1);
	if (action == SPDAction::NE()) return watabou::utils::Point(+1, -1);
	if (action == SPDAction::E()) return watabou::utils::Point(+1, 0);
	if (action == SPDAction::SE()) return watabou::utils::Point(+1, +1);
	if (action == SPDAction::S()) return watabou::utils::Point(0, +1);
	if (action == SPDAction::SW()) return watabou::utils::Point(-1, +1);
	if (action == SPDAction::W()) return watabou::utils::Point(-1, 0);
	if (action == SPDAction::NW()) return watabou::utils::Point(-1, -1);
	return watabou::utils::Point();
}

// Java: private GameAction actionFromStick( float x, float y ) (:438-462).
GameAction CellSelector::actionFromStick(float x, float y) {
	if (x > 0.5f) {
		if (y < -0.5f) {
			return SPDAction::NE();
		} else if (y > 0.5f) {
			return SPDAction::SE();
		} else if (x > 0.8f) {
			return SPDAction::E();
		}
	} else if (x < -0.5f) {
		if (y < -0.5f) {
			return SPDAction::NW();
		} else if (y > 0.5f) {
			return SPDAction::SW();
		} else if (x < -0.8f) {
			return SPDAction::W();
		}
	} else if (y > 0.8f) {
		return SPDAction::S();
	} else if (y < -0.8f) {
		return SPDAction::N();
	}
	return SPDAction::NONE();
}

// Java: public void processKeyHold() (:464-480).
void CellSelector::processKeyHold() {
	if (Dungeon::hero == nullptr) return;  // Java NPEs; the port guards.

	// prioritize moving by controller stick over moving via keys
	watabou::utils::Point stickDir = directionFromAction(leftStickAction);
	if (!stickDir.isZero() && heldDelay < 0) {
		enabled = Dungeon::hero->ready_ = true;
		Dungeon::observe();  // loud stub in this build
		if (moveFromActions({leftStickAction})) {
			Dungeon::hero->ready_ = false;
		}
	} else {
		watabou::utils::Point dir = directionFromAction(heldAction1);
		dir.offset(directionFromAction(heldAction2));
		if (!dir.isZero() && heldDelay <= 0) {
			enabled = Dungeon::hero->ready_ = true;
			Dungeon::observe();  // loud stub in this build
			if (moveFromActions({heldAction1, heldAction2})) {
				Dungeon::hero->ready_ = false;
			}
		}
	}
}

// Java: public void resetKeyHold() (:482-484).
void CellSelector::resetKeyHold() {
	heldAction1 = heldAction2 = heldAction3 = SPDAction::NONE();
}

// Java: public void cancel() (:486-493).
void CellSelector::cancel() {
	if (listener != nullptr) {
		listener->onSelect(std::nullopt);
	}

	GameScene::ready();
}

// Java: @Override public void reset() (:495-504).
void CellSelector::reset() {
	ScrollArea::reset();
	another = nullptr;
	if (pinching) {
		pinching = false;
		zoom(static_cast<float>(javaRound(camera_->zoom)));
	}
}

// Java: public void enable( boolean value ) (:506-510).
void CellSelector::enable(bool value) {
	if (enabled != value) {
		enabled = value;
	}
}

// Java: @Override public void destroy() (:512-516).
void CellSelector::destroy() {
	ScrollArea::destroy();
	watabou::input::KeyEvent::removeKeyListener(keyListener_);
	keyListener_ = nullptr;
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
