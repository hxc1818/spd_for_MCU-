// Wave 60 lane C tests: entity tails.
//
// WHAT THIS PINS
//  1. GooParticle (the particle Goo's spray and pump emitters pour): the
//     constructor's black colour, 0.3s lifespan and +50y acceleration; reset()
//     placing it and giving it an upward speed of magnitude [32,48); the
//     second-half fade; and the Emitter.Factory actually spawning one through
//     an Emitter.
//  2. WildMagic's wand effect dispatch: activate() now calls the virtual
//     Wand::fx(Ballistica, Callback) (the port-only no-arg overload is gone),
//     the callback runs onZap() with the same bolt, and the ability spends its
//     25 armor charge.
//  3. KindofMisc's artifact-slot bookkeeping: an Artifact lands in the
//     ARTIFACT slot, leaves the backpack, answers isEquipped, and unequip
//     clears the slot and returns it to the backpack.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave59_entity_visuals.cpp.

#include <cmath>
#include <cstdio>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WildMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GooParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/Random.h"

using spd::Ref;
using spd::makeRef;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
    Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
    abilities::mage::WildMagic;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::
    GooParticle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::artifacts::
    Artifact;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::armor::
    ClassArmor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::wands::
    Wand;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::mechanics::
    Ballistica;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::Callback;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Minimal concrete Level: setSize() fills the arrays Ballistica reads.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave60Level";
	}
};

// Exposes WildMagic's protected activate() (:60-131).
class TestableWildMagic : public WildMagic {
public:
	using WildMagic::activate;
};

// Records which Wand::fx overload the caller reached and the bolt it got.
// After Wave 60 the no-arg overload no longer exists, so an override of the
// Java signature is the only fx a caller can dispatch to.
class DispatchWand : public Wand {
public:
	int fxCalls = 0;
	bool onZapCalled = false;
	int fxCollision = -1;
	int zapCollision = -1;
	Ref<Callback> captured;

	void fx(const Ballistica& bolt,
	        const Ref<Callback>& callback) override {
		++fxCalls;
		fxCollision = bolt.collisionPos.value_or(-1);
		captured = callback;
	}

	void onZap(const Ballistica& bolt) override {
		onZapCalled = true;
		zapCollision = bolt.collisionPos.value_or(-1);
	}
};

// A concrete artifact: Artifact::activate() attaches passiveBuff(), which the
// base Artifact answers with null.
class TestArtifact : public Artifact {
public:
	Ref<ArtifactBuff> passiveBuff() override {
		return makeRef<ArtifactBuff>();
	}
};

}  // namespace

int main() {
	// ------------------------------------------------- 1: goo particle
	{
		Game::elapsed = 0.0f;

		const Ref<GooParticle> droplet = makeRef<GooParticle>();
		droplet->reset(12.0f, 34.0f);
		checkNear(droplet->x, 12.0f, "goo reset places x");
		checkNear(droplet->y, 34.0f, "goo reset places y");
		checkNear(droplet->acc.y, 50.0f, "goo accelerates downward");
		checkNear(droplet->ra, 0.0f, "goo is black (red channel)");
		// speed.polar() builds the vector from cos/sin, so the magnitude is
		// Random.Float(32,48) up to float rounding -- allow one ulp-scale
		// slack at both ends.
		const float speed = std::sqrt(droplet->speed.x * droplet->speed.x +
		                             droplet->speed.y * droplet->speed.y);
		check(speed >= 32.0f - 1e-3f && speed < 48.0f + 1e-3f,
		      "goo speed magnitude is in [32,48)");
		check(droplet->speed.y <= 0.0f,
		      "goo speed points upward (angle in [-PI,0])");
		check(!GooParticle::FACTORY->lightMode(),
		      "the goo factory uses normal blending");

		// Spawn through the factory: burst(1) emits exactly one particle.
		Emitter emitter;
		emitter.pos(0.0f, 0.0f, 8.0f, 8.0f);
		emitter.burst(GooParticle::FACTORY, 1);
		Game::elapsed = 0.01f;
		emitter.update();
		check(emitter.length == 1, "the goo factory spawned one particle");
		if (emitter.length == 1) {
			GooParticle* const spawned =
				static_cast<GooParticle*>(emitter.get(0).get());
			check(spawned->exists, "the spawned goo particle is alive");
			checkNear(spawned->scale.x, 4.0f * (0.3f - 0.01f) / 0.3f,
			          "the spawned goo shrinks with its remaining life");
			// Java: am = p > 0.5f ? (1 - p) * 2f : 1; -- a fade-IN over the
			// first half of the lifespan.
			checkNear(spawned->am,
			          (1.0f - (0.3f - 0.01f) / 0.3f) * 2.0f,
			          "goo fades in over its first half");

			Game::elapsed = 0.2f;
			emitter.update();
			checkNear(spawned->am, 1.0f,
			          "goo is fully opaque after its first half");
		}
		Game::elapsed = 0.0f;
	}

	// ------------------------------------------ 2: wild magic fx dispatch
	{
		Random::pushGenerator(static_cast<int64_t>(20261219));

		const Ref<Hero> hero = makeRef<Hero>();
		Dungeon::hero = hero;
		const Ref<TestLevel> level = makeRef<TestLevel>();
		level->setSize(9, 9);
		Dungeon::level = level;
		hero->pos = 0;

		// Exactly one shot of partial charge: the charge filter keeps the
		// wand, and the second/third-shot lists (2x/3x the per-shot cost) both
		// drop it, so the wand list stays at one and afterZap takes its real
		// no-wands-left tail.
		const Ref<DispatchWand> wand = makeRef<DispatchWand>();
		wand->curCharges = 0;
		wand->partialCharge = 0.5f;
		hero->belongings.backpack.items.add(wand);

		const Ref<ClassArmor> armor = makeRef<ClassArmor>();
		armor->charge = 100.0f;

		const Ref<TestableWildMagic> ability = makeRef<TestableWildMagic>();
		ability->activate(*armor, *hero, 4);

		check(wand->fxCalls == 1,
		      "WildMagic calls Wand::fx(bolt, callback) once");
		check(wand->captured != nullptr,
		      "Wand::fx received the wild magic callback");
		check(!wand->onZapCalled,
		      "fx only dispatches; onZap runs inside the callback");
		const Ballistica expected(0, 4, Ballistica::MAGIC_BOLT);
		check(wand->fxCollision == expected.collisionPos.value_or(-1),
		      "the bolt is Ballistica(hero.pos, cell, collisionProperties)");
		checkNear(armor->charge, 75.0f, "WildMagic spent its 25 charge");

		if (wand->captured != nullptr) {
			wand->captured->call();
		}
		check(wand->onZapCalled, "the fx callback runs onZap");
		check(wand->fxCollision == wand->zapCollision,
		      "onZap received the same bolt fx did");
		checkNear(wand->partialCharge, 0.0f,
		          "afterZap spends one shot of partial charge");

		Random::popGenerator();
		Dungeon::hero = nullptr;
		Dungeon::level = nullptr;
	}

	// --------------------------------------- 3: artifact slot equip
	{
		const Ref<Hero> hero = makeRef<Hero>();
		Dungeon::hero = hero;

		const Ref<TestArtifact> artifact = makeRef<TestArtifact>();
		hero->belongings.backpack.items.add(artifact);

		check(hero->belongings.artifact_ == nullptr,
		      "artifact slot starts empty");
		check(artifact->doEquip(hero.get()), "artifact doEquip succeeds");
		check(hero->belongings.artifact_ == artifact,
		      "the artifact lands in the artifact slot");
		check(!hero->belongings.backpack.items.contains(artifact),
		      "the equipped artifact left the backpack");
		check(artifact->isEquipped(hero.get()),
		      "isEquipped reads the artifact slot");

		check(artifact->doUnequip(hero.get(), true, false),
		      "artifact doUnequip succeeds");
		check(hero->belongings.artifact_ == nullptr,
		      "unequip clears the artifact slot");
		check(!artifact->isEquipped(hero.get()),
		      "isEquipped is false after unequip");
		check(hero->belongings.backpack.items.contains(artifact),
		      "the unequipped artifact returns to the backpack");

		Dungeon::hero = nullptr;
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave60 entity tails: all %d checks passed\n", g_checks);
	return 0;
}
