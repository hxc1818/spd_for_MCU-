// SPD C++17 port -- com.watabou.noosa.ScrollArea (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/ScrollArea.java
//
// PointerArea plus scroll-wheel support: it registers a ScrollEvent listener
// that forwards scrolls over `target` to onScroll(). Subclasses override
// onScroll (and the inherited onPointerDown/onPointerUp/onClick/onDrag/...).
//
// Listener registration: exactly like PointerArea (see PointerArea.h), the
// Java code registers `this`, a reference with GC lifetime. C++ cannot put
// `this` into a shared_ptr-owned listener list safely, so the area owns a
// small Proxy that forwards to it and is unregistered in destroy() (and the
// destructor, defensively).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class ScrollArea : public PointerArea {
public:
	// Java: public ScrollArea( Visual target )
	explicit ScrollArea(Visual* target);
	// Port-only overload: keeps the target alive, like PointerArea does.
	explicit ScrollArea(const spd::Ref<Visual>& target);
	// Java: public ScrollArea( float x, float y, float width, float height )
	ScrollArea(float x, float y, float width, float height);

	// Unregisters the scroll listener even if destroy() was never called.
	~ScrollArea() override;

	void destroy() override;

	// Port-only: the body of Java's anonymous ScrollEvent listener, kept
	// public like PointerArea::onSignal so tests can drive it directly. The
	// Proxy is what is actually registered.
	bool onScrollSignal(const spd::Ref<input::ScrollEvent>& event);

protected:
	// Java: protected void onScroll( ScrollEvent event ) {} -- subclasses
	// (e.g. ScrollPane.PointerController) override it.
	virtual void onScroll(const spd::Ref<input::ScrollEvent>& event);

private:
	class Proxy : public input::ScrollEvent::Listener {
	public:
		explicit Proxy(ScrollArea* owner) : owner_(owner) {}
		bool onSignal(const spd::Ref<input::ScrollEvent>& event) override;

	private:
		ScrollArea* owner_;
	};

	void registerScrollListener();

	spd::Ref<Proxy> scrollProxy_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
