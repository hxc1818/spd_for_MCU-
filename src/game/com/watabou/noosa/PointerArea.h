// SPD C++17 port -- com.watabou.noosa.PointerArea (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/PointerArea.java
//
// This is the class the batch brief calls "TouchArea": in SPD 4.0.3 the
// touch/mouse hit area is PointerArea (TouchArea.java existed before the
// v0.7.4 input refactor and was renamed). Subclasses override
// onPointerDown/onPointerUp/onClick/onDrag/onHoverStart/onHoverEnd.
//
// Listener registration: Java registers `this`, a reference with GC lifetime.
// C++ cannot put `this` into a shared_ptr-owned listener list safely, so the
// area owns a small Proxy that forwards to it and is unregistered in
// destroy(). Behaviour (including identity deduplication and
// givePointerPriority) is the same; the proxy simply lives as long as the
// area does.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Visual.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class PointerArea : public Visual {
public:
	// Java: public static final int ALWAYS_BLOCK, BLOCK_WHEN_ACTIVE, NEVER_BLOCK;
	static constexpr int ALWAYS_BLOCK = 0;
	static constexpr int BLOCK_WHEN_ACTIVE = 1;
	static constexpr int NEVER_BLOCK = 2;

	// Java: public PointerArea( Visual target )
	explicit PointerArea(Visual* target);
	// Port-only overload: keeps the target alive, like Java's strong
	// reference does (a raw pointer would dangle if the target is destroyed
	// first).
	explicit PointerArea(const spd::Ref<Visual>& target);

	// Java: public PointerArea( float x, float y, float width, float height )
	PointerArea(float x, float y, float width, float height);

	// Unregisters the listener even if destroy() was never called: the signal
	// owns the proxy, so dropping the area without this would leave a proxy
	// with a dangling owner.
	~PointerArea() override;

	void destroy() override;

	// The target can be the area itself.
	Visual* target = nullptr;

	int blockLevel = BLOCK_WHEN_ACTIVE;

	// Java: public boolean onSignal( PointerEvent event ) -- kept public so
	// subclasses can reason about it; the Proxy is what is registered.
	bool onSignal(const spd::Ref<input::PointerEvent>& event);

	void reset();
	void givePointerPriority();

protected:
	virtual void onPointerDown(const spd::Ref<input::PointerEvent>& event);
	virtual void onPointerUp(const spd::Ref<input::PointerEvent>& event);
	virtual void onClick(const spd::Ref<input::PointerEvent>& event);
	virtual void onDrag(const spd::Ref<input::PointerEvent>& event);
	virtual void onHoverStart(const spd::Ref<input::PointerEvent>& event);
	virtual void onHoverEnd(const spd::Ref<input::PointerEvent>& event);

	spd::Ref<input::PointerEvent> curEvent;
	bool hovered = false;

private:
	class Proxy : public input::PointerEvent::Listener {
	public:
		explicit Proxy(PointerArea* owner) : owner_(owner) {}
		void invalidate() { owner_ = nullptr; }
		bool isAlive() const { return owner_ != nullptr; }
		bool onSignal(const spd::Ref<input::PointerEvent>& event) override;
	private:
		PointerArea* owner_;
	};

	spd::Ref<Proxy> proxy_;
	spd::Ref<Visual> targetOwned_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
