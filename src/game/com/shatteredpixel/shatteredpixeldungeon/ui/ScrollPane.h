// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ScrollPane
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.java
//
// WHAT THIS IS
//   A scrollable viewport over a content Component. The content gets a private
//   Camera; a PointerController (a ScrollArea) drags that camera with the mouse
//   or the wheel, a thumb ColorBlock shows the vertical position, and the
//   zoom-in/zoom-out keys scroll continuously while held.
//
// PORT NOTES
//   * Two-phase construction (see Component.h): Java's constructor calls the
//     virtual createChildren(); C++ cannot, so the constructor only does the
//     non-virtual setup and init() builds the controller and the thumb. Call
//     init() right after construction, before layout()/scrollTo()/update().
//   * `content` is both a Java field and a method. C++ cannot have both with
//     one name, so the field is `content_` and the method keeps Java's name
//     content() (same convention as Gizmo's `camera_` / camera()).
//   * Java's inner class PointerController captures the ScrollPane implicitly;
//     the port passes it explicitly (`pane_`, a non-owning back pointer).
//   * Java's anonymous key listener becomes KeyListener, a proxy kept alive by
//     `keyListener` because Signal listeners are spd::Ref-owned.
//   * The key listener compares KeyBindings.getActionForKey(keyEvent) against
//     SPDAction.ZOOM_IN/ZOOM_OUT, exactly like Java. The bindings must have been
//     installed (SPDAction::installDefaultBindings or a loaded keybinds.dat).
//   - Camera ownership: Java stores the content Camera in `content.camera`
//     (a strong reference). Here `contentCamera_` owns it, `content_->camera_`
//     points at it, and it is registered in Camera's static list exactly where
//     Java calls Camera.add().
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/ScrollArea.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ScrollPane : public watabou::noosa::ui::Component {
public:
	// Java: protected static final int THUMB_COLOR = 0xFF7b8073;
	// The literal is an ARGB int in Java; static_cast keeps the same bit
	// pattern without a narrowing warning (the repo's 0xFF000000u pattern).
	static constexpr int THUMB_COLOR = static_cast<int>(0xFF7B8073u);
	// Java: protected static final float THUMB_ALPHA = 0.5f;
	static constexpr float THUMB_ALPHA = 0.5f;

	explicit ScrollPane(spd::Ref<watabou::noosa::ui::Component> content);
	~ScrollPane() override;

	void destroy() override;
	void update() override;

	void scrollTo(float x, float y);

	// Port addition: Java reads `content.camera.scroll.y` directly (WndJournal's
	// CatalogTab keeps one scroll position per tab). The camera is owned by
	// contentCamera_ (see the Camera ownership note), so the offset is read
	// through the content's camera.
	float scrollY() const {
		return content_ != nullptr && content_->camera_ != nullptr
		           ? content_->camera_->scroll.y
		           : 0.0f;
	}

	// Java: public Component content()
	spd::Ref<watabou::noosa::ui::Component> content();

	// Java: public void onClick( float x, float y ) {} -- subclasses hook it.
	virtual void onClick(float x, float y);

	// Java: public class PointerController extends ScrollArea (inner class).
	class PointerController : public watabou::noosa::ScrollArea {
	public:
		explicit PointerController(ScrollPane* pane);

	protected:
		// Java: @Override protected void onScroll( ScrollEvent event )
		void onScroll(const spd::Ref<watabou::input::ScrollEvent>& event) override;
		// Java: @Override protected void onPointerUp( PointerEvent event )
		void onPointerUp(const spd::Ref<watabou::input::PointerEvent>& event) override;
		// Java: @Override protected void onClick( PointerEvent event )
		void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override;
		// Java: @Override protected void onDrag( PointerEvent event )
		void onDrag(const spd::Ref<watabou::input::PointerEvent>& event) override;

	private:
		// Java: private void scroll( PointF current )
		void scroll(const watabou::utils::PointF& current);

		ScrollPane* pane_ = nullptr;
		float dragThreshold = 0;
		// Java: private boolean dragging = false;
		bool dragging = false;
		// Java: private PointF lastPos = new PointF();
		watabou::utils::PointF lastPos;
	};

protected:
	void createChildren() override;
	void layout() override;

	// Java: protected PointerController controller;
	spd::Ref<PointerController> controller;
	// Java: protected Signal.Listener<KeyEvent> keyListener;
	spd::Ref<watabou::input::KeyEvent::Listener> keyListener;
	// Java: protected Component content; (renamed: content() is the method)
	spd::Ref<watabou::noosa::ui::Component> content_;
	// Java: protected ColorBlock thumb;
	spd::Ref<watabou::noosa::ColorBlock> thumb;

private:
	class KeyListener : public watabou::input::KeyEvent::Listener {
	public:
		explicit KeyListener(ScrollPane* pane) : pane_(pane) {}
		void invalidate() { pane_ = nullptr; }
		bool onSignal(const spd::Ref<watabou::input::KeyEvent>& keyEvent) override;

	private:
		ScrollPane* pane_;
	};

	// Java: content.camera, kept alive here while it is registered in
	// Camera's static list.
	spd::Ref<watabou::noosa::Camera> contentCamera_;
	// Java: private float keyScroll = 0;
	float keyScroll = 0;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
