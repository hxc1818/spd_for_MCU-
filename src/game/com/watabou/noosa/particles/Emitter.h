// SPD C++17 port -- com.watabou.noosa.particles.Emitter (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/particles/Emitter.java
//
// Emitter is a Group that spawns particle Gizmos on a timer. A Factory decides
// what to spawn: start()/startDelayed() arm the emitter with an interval and an
// optional quantity, update() accumulates Game.elapsed and calls the factory
// once per elapsed interval, and autoKill retires the emitter when the last
// spawned particle is gone. burst() is the one-shot form (quantity, interval 0),
// pour() the continuous one (interval, no quantity limit).
//
// SEAMS (deviations forced by the C++ port, documented rather than hidden):
//
//  * BLENDING -- Java's draw() switches to Blending.Add ("light mode") around
//    super.draw() when the factory asked for it, and back to normal mode after.
//    The software Renderer has NO blend modes at all: it composites every quad
//    with the default SRC_ALPHA/ONE_MINUS_SRC_ALPHA path (see Renderer.h). So
//    both Java branches collapse to the same call here: Group::draw(). The
//    `lightMode` flag is still captured from Factory::lightMode() because it is
//    part of the emitter's state contract and later renderers may honour it.
//
//  * REVIVE -- Java overrides Gizmo.revive(). In this port Gizmo::revive() is
//    not virtual (Gizmo.h), so Emitter::revive() HIDES it instead of overriding
//    it: calls through an Emitter* get the emitter reset, calls through a
//    Gizmo* do not. TODO(Wave 40 lane D): noosa/Gizmo.h could make revive()
//    virtual, which would turn this into a real override; Gizmo.h is outside
//    this lane's files. The behaviour matches Java for every normal call site
//    (they all hold an Emitter*).
//
// Ownership: `target` and `factory` are non-owning pointers, exactly like the
// Java references (the same convention as PointerArea::target and Tweener's
// Gizmo*). The caller keeps them alive.
#pragma once

#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace particles {

class Emitter : public Group {
public:
	Emitter() = default;

	// Java: public static boolean freezeEmitters = false;
	// Global debug/mechanic switch: while frozen, emitters neither spawn nor
	// auto-kill. Set by the hourglass/swiftthistle mechanics.
	inline static bool freezeEmitters = false;

	// Java: public float x, y, width, height;
	// Spawn window when there is no target (or the offset window when
	// fillTarget is false).
	float x = 0;
	float y = 0;
	float width = 0;
	float height = 0;

	// Java: public boolean fillTarget = true;
	// true: spawn over the whole target. false: spawn over x/y/width/height
	// offset by the target's position.
	bool fillTarget = true;

	// Java: public boolean on = false;
	// Emitting switch: while on, update() spawns; setting it to false is the
	// "stop" operation. autoKill may then retire the emitter.
	bool on = false;

	// Java: public boolean autoKill = true;
	bool autoKill = true;

	// Java: abstract public static class Factory
	class Factory {
	public:
		virtual ~Factory() = default;

		// Java: abstract public void emit( Emitter emitter, int index,
		//                                 float x, float y );
		// `index` is the emitter's running spawn counter (count++ in
		// update()), so a factory can vary particles deterministically.
		virtual void emit(Emitter& emitter, int index, float x, float y) = 0;

		// Java: public boolean lightMode() { return false; }
		virtual bool lightMode() const { return false; }
	};

	// Java: public void pos( float x, float y )
	void pos(float posX, float posY);
	// Java: public void pos( PointF p )
	void pos(const utils::PointF& p);
	// Java: public void pos( float x, float y, float width, float height )
	void pos(float posX, float posY, float posW, float posH);
	// Java: public void pos( Visual target )
	void pos(Visual* newTarget);
	// Java: public void pos( Visual target, float x, float y, float width,
	//                        float height )
	void pos(Visual* newTarget, float posX, float posY, float posW, float posH);

	// Java: public void burst( Factory factory, int quantity )
	void burst(Factory* factoryArg, int quantityArg);
	// Java: public void pour( Factory factory, float interval )
	void pour(Factory* factoryArg, float intervalArg);
	// Java: public void start( Factory factory, float interval, int quantity )
	// The first spawn is delayed by a random part of the interval.
	void start(Factory* factoryArg, float intervalArg, int quantityArg);
	// Java: public void startDelayed( Factory factory, float interval,
	//                                 int quantity, float delay )
	void startDelayed(Factory* factoryArg, float intervalArg, int quantityArg,
	                  float delay);

	void update() override;

	// Java: @Override public void revive()
	// Hides Gizmo::revive(); see the REVIVE seam note above.
	void revive();

	void draw() override;

protected:
	// Java: protected boolean lightMode = false;
	// Recorded from the factory; the software renderer cannot apply it (see
	// the BLENDING seam note above).
	bool lightMode = false;

	// Java: protected Visual target;
	Visual* target = nullptr;

	// Java: protected float interval;
	float interval = 0;
	// Java: protected int quantity;
	int quantity = 0;

	// Java: protected int count;
	int count = 0;
	// Java: protected float time;
	float time = 0;

	// Java: protected Factory factory;
	Factory* factory = nullptr;

	// Java: protected boolean isFrozen()
	bool isFrozen() const;

	// Java: protected void emit( int index )
	// Spawns one particle by asking the factory, inside the active window.
	virtual void emit(int index);

private:
	// Java: private boolean started = false;
	bool started = false;
};

}  // namespace particles
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
