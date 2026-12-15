// Tests for the Emitter particle foundation.
//
// WHAT THIS PINS
//  1. pos() overloads: bounds are stored, a target can be set, and the
//     bounds-only form clears it; fillTarget/on/autoKill keep Java's defaults.
//  2. start()/startDelayed(): on/started arm the emitter, interval/quantity are
//     stored, count restarts at 0, and start() consumes one Random draw for a
//     delay in [0, interval).
//  3. Spawn cadence: time accumulates Game.elapsed and spawns once per
//     interval, with Java's strict `time > interval` (a tick landing exactly on
//     the interval does not fire); one tick can fire several times.
//  4. Quantity: burst() fires exactly the requested count in one tick and
//     flips `on` off; pour() has no limit and stays on.
//  5. autoKill: an idle emitter with no living particles retires itself;
//     living particles or autoKill=false keep it alive.
//  6. kill()/revive(): revive restores exists/alive/visible and resets
//     fillTarget, autoKill and the internal `started` flag.
//  7. Bounds: no target uses x/y/width/height; fillTarget uses the target's
//     scaled size; fillTarget=false offsets the emitter window by the target.
//  8. Freeze: while frozen (timeTotal > 1), update() spawns nothing and keeps
//     the armed state.
//  9. Ordering: emit() runs before Group::update(), so a particle spawned this
//     tick is also updated this tick; draw() keeps Group's child order (the
//     light-mode blend switch is a documented seam, see Emitter.h).
//
// Spawn positions are deterministic: every Random use is seeded explicitly.

#include <cstdio>
#include <vector>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Visual;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	if (diff > 1e-5f || diff < -1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

bool inRange(float v, float lo, float hi) {
	return v >= lo && v < hi;
}

// Exposes Emitter's protected state without changing it.
class ProbeEmitter : public Emitter {
public:
	Visual* targetForTest() const { return target; }
	float timeForTest() const { return time; }
	int countForTest() const { return count; }
	float intervalForTest() const { return interval; }
	int quantityForTest() const { return quantity; }
	bool lightModeForTest() const { return lightMode; }
};

struct Spawn {
	int index;
	float x;
	float y;
};

// Records every factory call; optionally adds real particles so the emitter's
// autoKill logic sees them as living children.
class RecordingFactory : public Emitter::Factory {
public:
	std::vector<Spawn> spawns;
	bool light = false;
	bool spawnParticles = false;

	void emit(Emitter& emitter, int index, float px, float py) override {
		Spawn s;
		s.index = index;
		s.x = px;
		s.y = py;
		spawns.push_back(s);
		if (spawnParticles) {
			emitter.add(spd::makeRef<Gizmo>());
		}
	}

	bool lightMode() const override { return light; }
};

class UpdateProbe : public Gizmo {
public:
	int updates = 0;
	void update() override { updates++; }
};

// Spawns one UpdateProbe per call so the test can observe Group::update order.
class SpawningFactory : public Emitter::Factory {
public:
	UpdateProbe* last = nullptr;

	void emit(Emitter& emitter, int index, float px, float py) override {
		(void)index;
		(void)px;
		(void)py;
		auto p = spd::makeRef<UpdateProbe>();
		last = p.get();
		emitter.add(p);
	}
};

std::vector<int> g_drawOrder;

class DrawProbe : public Gizmo {
public:
	explicit DrawProbe(int id) : id_(id) {}
	void draw() override { g_drawOrder.push_back(id_); }

private:
	int id_ = 0;
};

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	{
		ProbeEmitter e;
		checkNear(e.x, 0, "default x");
		checkNear(e.y, 0, "default y");
		checkNear(e.width, 0, "default width");
		checkNear(e.height, 0, "default height");
		check(e.fillTarget, "fillTarget defaults true");
		check(!e.on, "on defaults false");
		check(e.autoKill, "autoKill defaults true");
		check(e.targetForTest() == nullptr, "no target by default");

		e.pos(1, 2);
		checkNear(e.x, 1, "pos(x,y): x");
		checkNear(e.y, 2, "pos(x,y): y");
		checkNear(e.width, 0, "pos(x,y): width 0");
		checkNear(e.height, 0, "pos(x,y): height 0");

		e.pos(3, 4, 5, 6);
		checkNear(e.x, 3, "pos(x,y,w,h): x");
		checkNear(e.y, 4, "pos(x,y,w,h): y");
		checkNear(e.width, 5, "pos(x,y,w,h): width");
		checkNear(e.height, 6, "pos(x,y,w,h): height");

		Visual target(100, 200, 10, 20);
		e.pos(&target);
		check(e.targetForTest() == &target, "pos(target) sets the target");

		e.pos(7, 8);
		check(e.targetForTest() == nullptr, "pos(x,y) clears the target");

		e.pos(&target, 1, 2, 3, 4);
		check(e.targetForTest() == &target, "pos(target,...) keeps the target");
		checkNear(e.x, 1, "pos(target,...): x");
		checkNear(e.width, 3, "pos(target,...): width");

		PointF p(9, 10);
		e.pos(p);
		checkNear(e.x, 9, "pos(PointF): x");
		checkNear(e.y, 10, "pos(PointF): y");
		check(e.targetForTest() == nullptr, "pos(PointF) clears the target");
	}

	// ---------------------------------------------------------------- 2
	{
		RecordingFactory f;
		ProbeEmitter e;

		Random::pushGenerator(1234);
		const float expectedDelay = Random::Float(0.5f);
		Random::popGenerator();

		Random::pushGenerator(1234);
		e.start(&f, 0.5f, 4);
		Random::popGenerator();

		check(e.on, "start turns the emitter on");
		checkNear(e.intervalForTest(), 0.5f, "start stores the interval");
		checkEq(e.quantityForTest(), 4, "start stores the quantity");
		checkNear(e.timeForTest(), 0.5f - expectedDelay,
		          "start preloads time = interval - Random.Float(interval)");
		checkEq(e.countForTest(), 0, "start resets the spawn counter");

		e.startDelayed(&f, 0.5f, 0, 0.2f);
		checkNear(e.timeForTest(), 0.3f, "startDelayed uses the given delay");

		f.light = true;
		e.startDelayed(&f, 0.5f, 0, 0.0f);
		check(e.lightModeForTest(), "lightMode captured from the factory");

		f.light = false;
		e.startDelayed(&f, 0.5f, 0, 0.0f);
		check(!e.lightModeForTest(), "lightMode false when the factory says so");
	}

	// ---------------------------------------------------------------- 3
	{
		Game::elapsed = 0.25f;
		RecordingFactory f;
		ProbeEmitter e;
		e.startDelayed(&f, 0.5f, 0, 0.0f);
		checkEq(static_cast<int>(f.spawns.size()), 0, "nothing spawns before update");

		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 1, "one spawn after one interval");
		checkNear(e.timeForTest(), 0.25f, "time drains by one interval");
		checkEq(e.countForTest(), 1, "count tracks the spawns");

		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 1,
		        "no spawn when time lands exactly on the interval (strict >)");
		checkNear(e.timeForTest(), 0.5f, "time is exactly one interval");

		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 2, "next tick spawns again");

		// Zero elapsed time never spawns.
		Game::elapsed = 0.0f;
		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 2, "zero elapsed spawns nothing");

		// One long tick can fire several times.
		Game::elapsed = 0.6f;
		e.startDelayed(&f, 0.5f, 0, 0.0f);
		const int before = static_cast<int>(f.spawns.size());
		e.update();
		checkEq(static_cast<int>(f.spawns.size()) - before, 2,
		        "a 0.6s tick over a 0.5s interval spawns twice");
		check(e.on, "no quantity limit keeps the emitter on");
	}

	// ---------------------------------------------------------------- 4
	{
		Game::elapsed = 0.1f;
		RecordingFactory f;
		ProbeEmitter e;
		e.burst(&f, 3);
		check(e.on, "burst arms the emitter");

		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 3,
		        "burst spawns the whole quantity in one tick");
		check(!e.on, "burst turns off after the quantity");
		checkEq(f.spawns[0].index, 0, "spawn index 0");
		checkEq(f.spawns[1].index, 1, "spawn index 1");
		checkEq(f.spawns[2].index, 2, "spawn index 2");

		e.update();
		check(!e.exists, "autoKill retires an idle, empty emitter");
	}

	// ---------------------------------------------------------------- 5
	{
		Game::elapsed = 0.1f;

		// Living particles keep the emitter alive.
		RecordingFactory f;
		f.spawnParticles = true;
		ProbeEmitter e;
		e.burst(&f, 2);
		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 2, "two particles spawned");
		checkEq(e.countLiving(), 2, "two living children");
		e.update();
		check(e.exists, "autoKill keeps the emitter while particles live");

		for (int i = 0; i < e.length; i++) {
			spd::Ref<Gizmo> child = e.get(i);
			if (child) child->kill();
		}
		e.update();
		check(!e.exists, "autoKill fires once the particles die");

		// autoKill=false keeps it alive regardless.
		RecordingFactory g;
		ProbeEmitter idle;
		idle.autoKill = false;
		idle.burst(&g, 1);
		idle.update();
		idle.update();
		check(idle.exists, "autoKill=false keeps the emitter alive");

		// pour() has no quantity limit.
		RecordingFactory h;
		ProbeEmitter pourer;
		pourer.pour(&h, 0.25f);
		checkNear(pourer.intervalForTest(), 0.25f, "pour stores the interval");
		checkEq(pourer.quantityForTest(), 0, "pour has no quantity");
	}

	// ---------------------------------------------------------------- 6
	{
		Game::elapsed = 0.1f;
		RecordingFactory f;
		ProbeEmitter e;
		e.burst(&f, 1);
		e.update();
		check(!e.on, "burst finished");

		e.kill();
		check(!e.exists && !e.alive, "kill retires the emitter");

		e.visible = false;
		e.fillTarget = false;
		e.autoKill = false;
		e.revive();
		check(e.exists && e.alive, "revive restores exists/alive");
		check(e.visible, "revive forces visible");
		check(e.fillTarget, "revive resets fillTarget");
		check(e.autoKill, "revive resets autoKill");

		// If `started` were not reset, this update would auto-kill the empty
		// emitter. revive() clears it, so it must survive.
		e.update();
		check(e.exists, "revive resets started (no auto-kill on the next update)");
	}

	// ---------------------------------------------------------------- 7
	{
		Game::elapsed = 0.1f;

		// No target: the x/y/width/height window.
		Random::pushGenerator(99);
		RecordingFactory f;
		ProbeEmitter e;
		e.pos(10, 20, 4, 2);
		e.burst(&f, 2);
		e.update();
		Random::popGenerator();

		checkEq(static_cast<int>(f.spawns.size()), 2, "two window spawns");
		for (const Spawn& s : f.spawns) {
			check(inRange(s.x, 10, 14), "spawn x inside [x, x+width)");
			check(inRange(s.y, 20, 22), "spawn y inside [y, y+height)");
		}

		// fillTarget: the target's SCALED window.
		Visual target(100, 200, 10, 20);
		target.scale.set(2, 3);

		Random::pushGenerator(7);
		RecordingFactory g;
		ProbeEmitter fill;
		fill.pos(&target);
		fill.burst(&g, 2);
		fill.update();
		Random::popGenerator();

		checkEq(static_cast<int>(g.spawns.size()), 2, "two target spawns");
		for (const Spawn& s : g.spawns) {
			check(inRange(s.x, 100, 120), "fillTarget x uses target.width * scale.x");
			check(inRange(s.y, 200, 260), "fillTarget y uses target.height * scale.y");
		}

		// fillTarget=false: the emitter window offset by the target position.
		Random::pushGenerator(11);
		RecordingFactory h;
		ProbeEmitter offset;
		offset.pos(&target, 5, 7, 3, 4);
		offset.fillTarget = false;
		offset.burst(&h, 2);
		offset.update();
		Random::popGenerator();

		checkEq(static_cast<int>(h.spawns.size()), 2, "two offset spawns");
		for (const Spawn& s : h.spawns) {
			check(inRange(s.x, 105, 108), "offset x = target.x + x + [0,width)");
			check(inRange(s.y, 207, 211), "offset y = target.y + y + [0,height)");
		}
	}

	// ------------------------------------------------------- determinism
	{
		Game::elapsed = 0.3f;
		std::vector<Spawn> first;
		std::vector<Spawn> second;

		for (int run = 0; run < 2; run++) {
			Random::pushGenerator(4242);
			RecordingFactory f;
			ProbeEmitter e;
			e.pos(1, 2, 3, 4);
			e.burst(&f, 5);
			e.update();
			Random::popGenerator();
			if (run == 0) first = f.spawns; else second = f.spawns;
		}

		checkEq(static_cast<int>(first.size()), 5, "five deterministic spawns");
		bool same = first.size() == second.size();
		for (size_t i = 0; same && i < first.size(); i++) {
			same = first[i].index == second[i].index &&
			       first[i].x == second[i].x &&
			       first[i].y == second[i].y;
		}
		check(same, "same seed produces the same spawns");
	}

	// ---------------------------------------------------------------- 8
	{
		Game::elapsed = 0.25f;
		RecordingFactory f;
		ProbeEmitter e;
		e.burst(&f, 2);

		Emitter::freezeEmitters = true;
		Game::timeTotal = 0.5f;
		e.update();
		checkEq(static_cast<int>(f.spawns.size()), 2,
		        "freeze only applies once timeTotal > 1");

		RecordingFactory g;
		ProbeEmitter frozen;
		frozen.burst(&g, 2);
		Game::timeTotal = 2.0f;
		frozen.update();
		checkEq(static_cast<int>(g.spawns.size()), 0,
		        "frozen emitter does not spawn");
		check(frozen.on, "frozen emitter keeps its armed state");

		Emitter::freezeEmitters = false;
		frozen.update();
		checkEq(static_cast<int>(g.spawns.size()), 2, "unfreezing resumes spawning");

		Game::timeTotal = 0;
	}

	// ---------------------------------------------------------------- 9
	{
		Game::elapsed = 0.1f;
		SpawningFactory f;
		ProbeEmitter e;
		e.burst(&f, 1);
		e.update();
		check(f.last != nullptr, "factory spawned a particle");
		checkEq(f.last->updates, 1,
		        "spawned particle is updated in the same tick (emit before Group::update)");

		ProbeEmitter drawn;
		drawn.add(spd::makeRef<DrawProbe>(1));
		drawn.add(spd::makeRef<DrawProbe>(2));
		g_drawOrder.clear();
		drawn.draw();
		check(g_drawOrder.size() == 2 && g_drawOrder[0] == 1 && g_drawOrder[1] == 2,
		      "draw keeps Group's child order (no blend switch in the port)");
	}

	// Clean up the statics touched above.
	Game::elapsed = 0.0f;
	Game::timeTotal = 0.0f;
	Emitter::freezeEmitters = false;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("emitter: all %d checks passed\n", g_checks);
	return 0;
}
