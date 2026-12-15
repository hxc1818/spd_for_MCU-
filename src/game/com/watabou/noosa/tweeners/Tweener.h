// SPD C++17 port -- com.watabou.noosa.tweeners.Tweener (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/tweeners/Tweener.java
//
// A Tweener is a Gizmo that advances a float `elapsed` by Game.elapsed every
// frame and drives a subclass's updateValues(progress) with
// progress = elapsed / interval. When elapsed reaches interval it applies
// progress 1 exactly, calls onComplete() and kills itself. Java's
// Listener interface becomes a nested abstract class (same shape as
// MovieClip::Listener in this port).
//
// Ownership: `target` and `listener` are non-owning pointers, exactly like
// Gizmo::parent. The scene group owns the tweener and the target; a listener
// is owned by whoever registered it. Delayer passes a null target.
//
// Java's field is `Gizmo target` (not Visual), so a Camera can be tweened too;
// the type is kept as Gizmo* for the same reason.
#pragma once

#include "game/com/watabou/noosa/Gizmo.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

class Tweener : public Gizmo {
public:
	class Listener {
	public:
		virtual ~Listener() = default;
		virtual void onComplete(Tweener* tweener) = 0;
	};

	Tweener(Gizmo* targetGizmo, float intervalTime);

	// Java: public Gizmo target;
	Gizmo* target = nullptr;

	// Java: public float interval; public float elapsed;
	float interval = 0;
	float elapsed = 0;

	// Java: public Listener listener;
	Listener* listener = nullptr;

	void update() override;

	// Java: public void stop( boolean complete )
	void stop(bool complete);

protected:
	// Java: protected void onComplete()
	virtual void onComplete();

	// Java: abstract protected void updateValues( float progress )
	virtual void updateValues(float progress) = 0;
};

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
