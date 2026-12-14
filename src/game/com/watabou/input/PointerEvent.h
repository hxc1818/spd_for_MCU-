// SPD C++17 port -- com.watabou.input.PointerEvent (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/input/PointerEvent.java
//
// Mouse/touch events are queued by the platform layer and dispatched once per
// frame by processPointerEvents(). Listeners (PointerArea, ScrollArea, ...)
// are a stack-mode Signal: newest first, and a listener returning true stops
// the dispatch.
//
// The event lifecycle is the subtle part, reproduced exactly:
//  * HOVER events are dispatched first (so a drag can be synthesised).
//  * A DOWN for an already-active pointer id dispatches the ORIGINAL event
//    with its position updated (that is how dragging works: PointerArea sees
//    `event == curEvent` and calls onDrag).
//  * A repeat DOWN while still DOWN dispatches NULL, the drag signal.
//  * UP/CANCEL dispatch the original event after flipping its type.
#pragma once

#include <map>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Signal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class PointerEvent {
public:
	enum class Type {
		DOWN,
		UP,
		CANCEL,
		HOVER
	};

	// Java: button constants from libGDX Input.Buttons.
	static constexpr int NONE = -1;
	static constexpr int LEFT = 0;
	static constexpr int RIGHT = 1;
	static constexpr int MIDDLE = 2;
	static constexpr int BACK = 3;
	static constexpr int FORWARD = 4;

	using Listener = utils::Signal<spd::Ref<PointerEvent>>::Listener;

	utils::PointF start;
	utils::PointF current;
	int id = 0;
	Type type = Type::HOVER;
	int button = NONE;
	bool handled = false;  // hover events: ensures hover ends even with overlaps

	PointerEvent(int x, int y, int id, Type type);
	PointerEvent(int x, int y, int id, Type type, int button);

	void update(const PointerEvent& other);
	void update(int x, int y);

	PointerEvent& up();
	PointerEvent& cancel();
	PointerEvent& handle();

	// ---- static members (Java's Static members section) ----
	static void addPointerListener(const spd::Ref<Listener>& listener);
	static void removePointerListener(const spd::Ref<Listener>& listener);
	static void clearListeners();

	static utils::PointF currentHoverPos();
	static void setHoverPos(const utils::PointF& pos);

	static void addPointerEvent(const spd::Ref<PointerEvent>& event);
	static void addIfExisting(const spd::Ref<PointerEvent>& event);
	static void processPointerEvents();

	// Java: public static boolean clearKeyboardThisPress = true;
	inline static bool clearKeyboardThisPress = true;
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
