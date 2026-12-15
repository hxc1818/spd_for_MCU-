// SPD C++17 port -- com.watabou.noosa.particles.Emitter. See Emitter.h.
#include "game/com/watabou/noosa/particles/Emitter.h"

#include "compat/compat.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace particles {

void Emitter::pos(float posX, float posY) {
	pos(posX, posY, 0, 0);
}

void Emitter::pos(const utils::PointF& p) {
	pos(p.x, p.y, 0, 0);
}

void Emitter::pos(float posX, float posY, float posW, float posH) {
	x = posX;
	y = posY;
	width = posW;
	height = posH;

	target = nullptr;
}

void Emitter::pos(Visual* newTarget) {
	target = newTarget;
}

void Emitter::pos(Visual* newTarget, float posX, float posY, float posW, float posH) {
	pos(posX, posY, posW, posH);
	pos(newTarget);
}

void Emitter::burst(Factory* factoryArg, int quantityArg) {
	start(factoryArg, 0, quantityArg);
}

void Emitter::pour(Factory* factoryArg, float intervalArg) {
	start(factoryArg, intervalArg, 0);
}

void Emitter::start(Factory* factoryArg, float intervalArg, int quantityArg) {
	// Java: by default the delay is random, up to the interval.
	startDelayed(factoryArg, intervalArg, quantityArg,
	             utils::Random::Float(intervalArg));
}

void Emitter::startDelayed(Factory* factoryArg, float intervalArg, int quantityArg,
                           float delay) {
	// Java would throw an NPE on factory.lightMode() below.
	SPD_ASSERT(factoryArg != nullptr, "Emitter.start: factory is null");

	factory = factoryArg;
	lightMode = factoryArg->lightMode();

	interval = intervalArg;
	quantity = quantityArg;

	count = 0;
	time = intervalArg - delay;

	on = true;
	started = true;
}

bool Emitter::isFrozen() const {
	// Java: return Game.timeTotal > 1 && freezeEmitters;
	return Game::timeTotal > 1 && freezeEmitters;
}

void Emitter::update() {
	if (isFrozen()) {
		return;
	}

	if (on) {
		time += Game::elapsed;
		// Strict `>`, exactly like Java: a full interval accumulated exactly
		// fires on the next tick, not this one.
		while (time > interval) {
			time -= interval;
			emit(count++);
			if (quantity > 0 && count >= quantity) {
				on = false;
				break;
			}
		}
	} else if (started && autoKill && countLiving() == 0) {
		kill();
	}

	Group::update();
}

void Emitter::revive() {
	// Java: ensure certain emitter variables default to true
	started = false;
	visible = true;
	fillTarget = true;
	autoKill = true;
	Gizmo::revive();
}

void Emitter::emit(int index) {
	if (target == nullptr) {
		factory->emit(*this, index,
		              x + utils::Random::Float(width),
		              y + utils::Random::Float(height));
	} else {
		if (fillTarget) {
			// Java uses target.width()/height(), i.e. the scaled size.
			factory->emit(*this, index,
			              target->x + utils::Random::Float(target->widthScaled()),
			              target->y + utils::Random::Float(target->heightScaled()));
		} else {
			factory->emit(*this, index,
			              target->x + x + utils::Random::Float(width),
			              target->y + y + utils::Random::Float(height));
		}
	}
}

void Emitter::draw() {
	// Java:
	//   if (lightMode) { Blending.setLightMode(); super.draw();
	//                    Blending.setNormalMode(); }
	//   else super.draw();
	//
	// SEAM: the software Renderer has no blend modes (it always composites
	// with SRC_ALPHA/ONE_MINUS_SRC_ALPHA -- see Renderer.h), so there is no
	// additive "light mode" to switch to. Both branches are the same call
	// here; the flag is kept for renderers that can honour it later.
	Group::draw();
}

}  // namespace particles
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
