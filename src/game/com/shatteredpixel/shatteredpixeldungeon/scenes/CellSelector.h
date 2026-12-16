// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.CellSelector (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   CellSelector.java
//
// WHAT THIS IS: the cell-picking input layer over the dungeon tilemap. It is a
// ScrollArea on the tilemap: clicks select a cell (prioritising the hero, then
// mobs, then heaps, then the raw tile), the wheel and pinch gestures zoom the
// camera, dragging pans it, and held movement keys / the controller stick feed
// the hero's turn scheduler.
//
// PORT NOTES / SEAMS
//   * The tilemap is a Ref and the ScrollArea Ref overload keeps it alive; Java
//     stores the same strong reference. `target` is always the DungeonTilemap
//     this selector was built for, so the Java cast is a static_cast.
//   * `Hero::handle(int)` is NOT ported (Hero.h: UI input; tests set curAction
//     directly). requestHeroMove() in the .cpp is the documented seam: it keeps
//     Java's call structure, logs the first ignored cell and returns false.
//   * GameScene.cancel()/cancelCellSelector()/interfaceBlockingHero() are not
//     declared by the ported GameScene. The .cpp ports the representable parts
//     (hero curAction/resting reset, showingWindow()) as documented local
//     helpers; cancelCellSelector() has no GameScene-owned selector to cancel
//     and answers false.
//   * Dungeon.observe() keeps Java's calls; it is a loud stub in this build.
//   * Dungeon.hero is a Ref: Java's bare dereferences become documented null
//     guards (Java would NPE in the headless state).
//   * PointerArea::reset() is not virtual in C++, so reset() here HIDES it
//     (same documented pattern as DungeonTilemap::overlapsPoint).
//   * Java's `Integer cell` (nullable) is std::optional<int32_t>; nullopt is
//     Java's null.
//   * `camera.zoom` is the Camera field; Java's `camera.zoom(value)` method is
//     zoomTo(value) in the port (the field keeps the Java name).
//   * Math.round(float) is floor(x + 0.5), not std::lround (which rounds half
//     away from zero), see javaRound() in the .cpp.
//   * SPDAction.ZOOM_IN and friends are functions in the port:
//     SPDAction::ZOOM_IN().
#pragma once

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>

#include "compat/compat.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/ScrollArea.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace tiles {
class DungeonTilemap;
}  // namespace tiles

namespace scenes {

class CellSelector : public watabou::noosa::ScrollArea {
public:
	// Java: public static abstract class Listener (:518-524).
	class Listener {
	public:
		virtual ~Listener() = default;

		// Java: public abstract void onSelect( Integer cell );
		// std::nullopt is Java's null (the cancel() signal).
		virtual void onSelect(std::optional<int32_t> cell) = 0;

		// Java: public void onRightClick( Integer cell ){} -- no-op default.
		virtual void onRightClick(std::optional<int32_t> cell) { (void)cell; }

		// Java: public abstract String prompt();
		virtual std::string prompt() = 0;
	};

	// Java: public CellSelector( DungeonTilemap map ) (:54-62).
	explicit CellSelector(spd::Ref<tiles::DungeonTilemap> map);

	// Java: public Listener listener = null; (:48). A Ref because Java's field
	// pins the (usually anonymous) listener.
	spd::Ref<Listener> listener;

	// Java: public boolean enabled; (:50).
	bool enabled = false;

	// Java: public void select( int cell, int button ) (:152-171).
	void select(int32_t cell, int button);

	// Java: @Override public void update() (:355-390).
	void update() override;

	// Java: public void processKeyHold() (:464-480).
	void processKeyHold();
	// Java: public void resetKeyHold() (:482-484).
	void resetKeyHold();

	// Java: public void cancel() (:486-493).
	void cancel();

	// Java: @Override public void reset() (:495-504). Hides
	// PointerArea::reset(), which is not virtual in C++.
	void reset();

	// Java: public void enable( boolean value ) (:506-510).
	void enable(bool value);

	// Java: @Override public void destroy() (:512-516).
	void destroy() override;

protected:
	// Java: @Override protected void onScroll( ScrollEvent event ) (:66-76).
	void onScroll(const spd::Ref<watabou::input::ScrollEvent>& event) override;
	// Java: @Override protected void onClick( PointerEvent event ) (:78-127).
	void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override;
	// Java: @Override protected void onPointerDown( PointerEvent event )
	// (:178-199).
	void onPointerDown(
	    const spd::Ref<watabou::input::PointerEvent>& event) override;
	// Java: @Override protected void onPointerUp( PointerEvent event )
	// (:201-217).
	void onPointerUp(const spd::Ref<watabou::input::PointerEvent>& event)
	    override;
	// Java: @Override protected void onDrag( PointerEvent event ) (:222-247).
	void onDrag(const spd::Ref<watabou::input::PointerEvent>& event) override;

private:
	// Java: private float zoom( float value ) (:129-150).
	float zoom(float value);

	// Java: private boolean moveFromActions( GameAction... actions )
	// (:395-424). Java's varargs become an initializer_list.
	bool moveFromActions(
	    std::initializer_list<watabou::input::GameAction> actions);

	// Java: private Point directionFromAction( GameAction action )
	// (:426-436).
	watabou::utils::Point directionFromAction(
	    watabou::input::GameAction action);

	// Java: private GameAction actionFromStick( float x, float y )
	// (:438-462).
	watabou::input::GameAction actionFromStick(float x, float y);

	// Java: private static float initialDelay() (:258-273).
	static float initialDelay();

	// Java's anonymous Signal.Listener<KeyEvent> keyListener (:275-351).
	class KeyListener;

	// Java: private float dragThreshold; (:52)
	float dragThreshold = 0.0f;
	// Java: private float mouseZoom; (:64)
	float mouseZoom = 1.0f;

	// Java: private boolean pinching = false; private PointerEvent another;
	// private float startZoom; private float startSpan; (:173-176)
	bool pinching = false;
	spd::Ref<watabou::input::PointerEvent> another;
	float startZoom = 1.0f;
	float startSpan = 1.0f;

	// Java: private boolean dragging = false; private PointF lastPos
	// (:219-220).
	bool dragging = false;
	watabou::utils::PointF lastPos;

	// Java: private GameAction heldAction1/2/3 = SPDAction.NONE; (:250-253)
	// private float heldDelay = 0f; private boolean delayingForRelease
	// (:255-256).
	watabou::input::GameAction heldAction1;
	watabou::input::GameAction heldAction2;
	watabou::input::GameAction heldAction3;
	float heldDelay = 0.0f;
	bool delayingForRelease = false;

	// Java: private Signal.Listener<KeyEvent> keyListener; -- held as a Ref
	// because the Signal owns its listeners.
	spd::Ref<KeyListener> keyListener_;

	// Java: private GameAction leftStickAction = SPDAction.NONE; (:353)
	watabou::input::GameAction leftStickAction;

	// Java: private int lastCellMoved = 0; (:393)
	int32_t lastCellMoved = 0;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
