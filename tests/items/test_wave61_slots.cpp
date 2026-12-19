// Wave 61 lane C: artifact equip, the misc three-slot swap and the arcane
// bomb's goo warning.
//
// WHAT THIS PINS
//  1. Artifact::doEquip (Artifact.java:66-96): a second artifact of the same
//     class (in the artifact OR the misc slot) is refused and leaves every
//     slot untouched; a non-unique artifact is refused inside a VaultLevel
//     while a unique one equips; a successful equip identifies the artifact.
//  2. KindofMisc::doEquip (KindofMisc.java:40-170): the three-slot swap
//     window path returns false with every slot untouched, and the misc-slot
//     re-arrangement still runs without a window (a ring out of misc when the
//     ring slot is free, an artifact out of misc when the artifact slot is).
//  3. KindofMisc::SwapWindow (:68-133): the enabled[] rows (empty slots
//     disabled, forced swap disabling the artifact row for ring/ring and the
//     ring row for artifact/artifact) and onSelect's quickslot dance --
//     unequip the chosen item, re-arrange the misc slot, re-equip the incoming
//     item, restore its own quickslot or take the unequipped item's slot. A
//     cursed chosen item refuses; the incoming item returns to the backpack.
//  4. ArcaneBombFuse::ignite/snuff (ArcaneBomb.java:102-140): the delayed VFX
//     actor pours GooParticle.FACTORY into every reachable cell's emitter and
//     snuff() turns them all off; a bomb held by no heap pours nothing.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/items/test_wave58_equip.cpp.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GooParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ArcaneBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace artifacts = items::artifacts;
namespace bombs = items::bombs;
namespace rings = items::rings;
namespace levels = spdn::levels;
namespace scenes = spdn::scenes;
namespace wutils = spd::game::com::watabou::utils;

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

void checkStr(const std::string& got, const std::string& want,
              const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

// The no-exceptions abort has no stack trace, so a marker before each step
// tells a CI log which call aborted.
void step(const char* name) {
	std::fprintf(stderr, "[step] %s\n", name);
}

// ---------------------------------------------------------------------------
// World fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave61.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

void resetWorld() {
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::quickslot.reset();
	actors::Actor::clear();
	wutils::Random::resetGenerators();
}

spd::Ref<heroes::Hero> installHero() {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 9;
	hero->HP = 100;
	hero->HT = 100;
	spdn::Dungeon::hero = hero;
	return hero;
}

spd::Ref<TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	level->heroFOV.assign(static_cast<size_t>(w * h), 0);
	level->visited.assign(static_cast<size_t>(w * h), 0);
	spdn::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// Test doubles
// ---------------------------------------------------------------------------

// A concrete artifact with a controllable class identity: Artifact::doEquip's
// cannot-wear-two test compares the JVM binary names, so two of these are
// "the same class" while TestArtifact and OtherTestArtifact are not.
class TestArtifact : public artifacts::Artifact {
public:
	TestArtifact() { defaultAction_ = spd::String("USE"); }

	const char* javaClassName() const override {
		return "com.testwave61.TestArtifact";
	}

	spd::Ref<ArtifactBuff> passiveBuff() override {
		return spd::makeRef<ArtifactBuff>();
	}
};

class OtherTestArtifact : public artifacts::Artifact {
public:
	const char* javaClassName() const override {
		return "com.testwave61.OtherTestArtifact";
	}

	spd::Ref<ArtifactBuff> passiveBuff() override {
		return spd::makeRef<ArtifactBuff>();
	}
};

// The pieces of GameScene the emitter code touches (test_cell_emitter's
// Fixture): the static scene pointer with an effects group.
struct SceneFixture {
	spd::Ref<scenes::GameScene> scene;

	SceneFixture() {
		scene = spd::makeRef<scenes::GameScene>();
		scene->effects = spd::makeRef<noosa::Group>();
		scenes::GameScene::scene = scene.get();
	}

	~SceneFixture() { scenes::GameScene::scene = nullptr; }
};

// ---------------------------------------------------------------------------
// 1. Artifact::doEquip
// ---------------------------------------------------------------------------

void testArtifactCannotWearTwo() {
	step("artifact: cannot wear two");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<TestArtifact> first = spd::makeRef<TestArtifact>();
	hero->belongings.artifact_ = first;

	const spd::Ref<TestArtifact> second = spd::makeRef<TestArtifact>();
	second->collect(&hero->belongings.backpack);
	check(!second->doEquip(hero.get()),
	      "a second artifact of the same class refuses");
	check(hero->belongings.artifact_.get() == first.get(),
	      "the artifact slot keeps the first artifact");
	check(hero->belongings.misc_ == nullptr, "the misc slot stays empty");
	check(hero->belongings.backpack.contains(second.get()),
	      "the refused artifact stays in the backpack");

	// The same class in the MISC slot is refused too (:70).
	hero->belongings.artifact_ = nullptr;
	hero->belongings.misc_ = first;
	const spd::Ref<TestArtifact> third = spd::makeRef<TestArtifact>();
	third->collect(&hero->belongings.backpack);
	check(!third->doEquip(hero.get()),
	      "a second artifact of the same class in misc refuses");
	check(hero->belongings.misc_.get() == first.get(),
	      "the misc slot keeps the first artifact");

	// A different artifact class is not "two of the same" and equips.
	hero->belongings.misc_ = nullptr;
	const spd::Ref<OtherTestArtifact> other = spd::makeRef<OtherTestArtifact>();
	other->collect(&hero->belongings.backpack);
	check(other->doEquip(hero.get()),
	      "a different artifact class equips past the check");
	check(hero->belongings.artifact_.get() == other.get(),
	      "the different artifact took the artifact slot");
}

void testArtifactVaultGate() {
	step("artifact: vault gate");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();
	const spd::Ref<levels::VaultLevel> vault =
		spd::makeRef<levels::VaultLevel>();
	spdn::Dungeon::level = vault;

	const spd::Ref<TestArtifact> artifact = spd::makeRef<TestArtifact>();
	artifact->unique = false;
	artifact->collect(&hero->belongings.backpack);
	check(!artifact->doEquip(hero.get()),
	      "a non-unique artifact refuses inside the vault");
	check(hero->belongings.artifact_ == nullptr,
	      "the vault refusal equips nothing");

	artifact->unique = true;
	check(artifact->doEquip(hero.get()),
	      "a unique artifact equips inside the vault");
	check(hero->belongings.artifact_.get() == artifact.get(),
	      "the unique artifact took the artifact slot");
	check(artifact->isIdentified(),
	      "a successful Artifact::doEquip identifies the artifact");
}

// ---------------------------------------------------------------------------
// 2. KindofMisc::doEquip's slot bookkeeping
// ---------------------------------------------------------------------------

void testMiscRearrange() {
	step("misc: re-arrange without the window");
	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = installHero();
		// An artifact equips while the artifact slot is taken, a ring sits in
		// misc and the ring slot is free: the ring is re-arranged out of misc
		// and the incoming artifact takes misc (:44-54).
		const spd::Ref<OtherTestArtifact> artifactA =
			spd::makeRef<OtherTestArtifact>();
		const spd::Ref<rings::Ring> miscRing = spd::makeRef<rings::Ring>();
		hero->belongings.artifact_ = artifactA;
		hero->belongings.misc_ = miscRing;
		hero->belongings.ring_ = nullptr;

		const spd::Ref<TestArtifact> incoming = spd::makeRef<TestArtifact>();
		incoming->collect(&hero->belongings.backpack);
		check(incoming->doEquip(hero.get()),
		      "an artifact equips when misc holds a ring and ring is free");
		check(hero->belongings.ring_.get() == miscRing.get(),
		      "the misc ring moved to the ring slot");
		check(hero->belongings.misc_.get() == incoming.get(),
		      "the artifact took the freed misc slot");
		check(hero->belongings.artifact_.get() == artifactA.get(),
		      "the artifact slot is untouched");
	}
	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = installHero();
		// A ring equips while an artifact sits in misc and the artifact slot
		// is free: the artifact is re-arranged (:55-66).
		const spd::Ref<TestArtifact> miscArtifact =
			spd::makeRef<TestArtifact>();
		hero->belongings.misc_ = miscArtifact;
		hero->belongings.artifact_ = nullptr;
		hero->belongings.ring_ = spd::makeRef<rings::Ring>();

		const spd::Ref<rings::Ring> incoming = spd::makeRef<rings::Ring>();
		incoming->collect(&hero->belongings.backpack);
		check(incoming->doEquip(hero.get()),
		      "a ring equips when misc holds an artifact and artifact is free");
		check(hero->belongings.artifact_.get() == miscArtifact.get(),
		      "the misc artifact moved to the artifact slot");
		check(hero->belongings.misc_.get() == incoming.get(),
		      "the ring took the freed misc slot (ring slot was full)");
	}
}

void testMiscEquipFullReturnsFalse() {
	step("misc: full slots open the window and return false");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<OtherTestArtifact> artifactA =
		spd::makeRef<OtherTestArtifact>();
	const spd::Ref<rings::Ring> miscRing = spd::makeRef<rings::Ring>();
	const spd::Ref<rings::Ring> ringX = spd::makeRef<rings::Ring>();
	hero->belongings.artifact_ = artifactA;
	hero->belongings.misc_ = miscRing;
	hero->belongings.ring_ = ringX;

	const spd::Ref<TestArtifact> incoming = spd::makeRef<TestArtifact>();
	incoming->collect(&hero->belongings.backpack);
	check(!incoming->doEquip(hero.get()),
	      "a third misc item opens the swap window and returns false");
	check(hero->belongings.artifact_.get() == artifactA.get(),
	      "the window path leaves the artifact slot");
	check(hero->belongings.misc_.get() == miscRing.get(),
	      "the window path leaves the misc slot");
	check(hero->belongings.ring_.get() == ringX.get(),
	      "the window path leaves the ring slot");
	check(hero->belongings.backpack.contains(incoming.get()),
	      "the incoming item stays in the backpack");
}

// ---------------------------------------------------------------------------
// 3. KindofMisc::SwapWindow
// ---------------------------------------------------------------------------

void testSwapWindowEnabled() {
	step("swap window: enabled rows");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	// Empty slots are disabled.
	{
		const std::array<spd::Ref<items::KindofMisc>, 3> miscs = {
			nullptr, nullptr, nullptr};
		const spd::Ref<items::KindofMisc> incoming =
			spd::makeRef<TestArtifact>();
		const spd::Ref<items::KindofMisc::SwapWindow> wnd =
			spd::makeRef<items::KindofMisc::SwapWindow>(incoming,
			                                           hero.get(), miscs);
		check(!wnd->enabled(0) && !wnd->enabled(1) && !wnd->enabled(2),
		      "empty rows are disabled");
		checkEq(static_cast<int>(wnd->width()), 144,
		        "the swap window uses WIDTH_L in landscape");
		// Children: blocker, shadow, chrome, IconTitle, message, 3 buttons.
		const spd::Ref<spdn::ui::RedButton> secondButton =
			std::static_pointer_cast<spdn::ui::RedButton>(wnd->get(6));
		checkStr(secondButton->text(), "---",
		         "a null misc row is labelled ---");
		check(!secondButton->active, "a disabled row's button is inactive");
	}

	// Equipping a ring while misc holds a ring forces the artifact row off
	// (:81-82).
	{
		const std::array<spd::Ref<items::KindofMisc>, 3> miscs = {
			spd::makeRef<OtherTestArtifact>(), spd::makeRef<rings::Ring>(),
			spd::makeRef<rings::Ring>()};
		const spd::Ref<items::KindofMisc> incoming =
			spd::makeRef<rings::Ring>();
		const spd::Ref<items::KindofMisc::SwapWindow> wnd =
			spd::makeRef<items::KindofMisc::SwapWindow>(incoming,
			                                           hero.get(), miscs);
		check(!wnd->enabled(0),
		      "ring/ring forces the artifact row off");
		check(wnd->enabled(1) && wnd->enabled(2), "the ring rows stay on");
	}

	// Equipping an artifact while misc holds an artifact forces the ring row
	// off (:83-84).
	{
		const std::array<spd::Ref<items::KindofMisc>, 3> miscs = {
			spd::makeRef<OtherTestArtifact>(),
			spd::makeRef<TestArtifact>(), spd::makeRef<rings::Ring>()};
		const spd::Ref<items::KindofMisc> incoming =
			spd::makeRef<TestArtifact>();
		const spd::Ref<items::KindofMisc::SwapWindow> wnd =
			spd::makeRef<items::KindofMisc::SwapWindow>(incoming,
			                                           hero.get(), miscs);
		check(!wnd->enabled(2),
		      "artifact/artifact forces the ring row off");
		check(wnd->enabled(0) && wnd->enabled(1),
		      "the artifact rows stay on");
	}
}

// Index 2 (the ring slot) chosen while equipping an Artifact: the ring in misc
// is moved to the ring slot and the incoming artifact takes misc.
void testSwapWindowSelectRingSlot() {
	step("swap window: select ring slot");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<OtherTestArtifact> artifactA =
		spd::makeRef<OtherTestArtifact>();
	const spd::Ref<rings::Ring> miscRing = spd::makeRef<rings::Ring>();
	const spd::Ref<rings::Ring> ringX = spd::makeRef<rings::Ring>();
	hero->belongings.artifact_ = artifactA;
	hero->belongings.misc_ = miscRing;
	hero->belongings.ring_ = ringX;

	const spd::Ref<TestArtifact> incoming = spd::makeRef<TestArtifact>();
	incoming->collect(&hero->belongings.backpack);
	// The unequipped ring's quickslot, which the incoming item inherits
	// because its own defaultAction() is non-null (:119-123).
	spdn::Dungeon::quickslot.setSlot(5, ringX);

	const std::array<spd::Ref<items::KindofMisc>, 3> miscs = {
		artifactA, miscRing, ringX};
	const spd::Ref<items::KindofMisc::SwapWindow> wnd =
		spd::makeRef<items::KindofMisc::SwapWindow>(incoming, hero.get(),
		                                           miscs);
	wnd->onSelect(2);

	check(hero->belongings.artifact_.get() == artifactA.get(),
	      "the artifact slot is untouched");
	check(hero->belongings.ring_.get() == miscRing.get(),
	      "the misc ring moved into the ring slot");
	check(hero->belongings.misc_.get() == incoming.get(),
	      "the incoming artifact took the misc slot");
	check(hero->belongings.backpack.contains(ringX.get()),
	      "the swapped-out ring was collected");
	check(spdn::Dungeon::quickslot.getItem(5).get() == incoming.get(),
	      "the incoming item took the unequipped item's quickslot");
	check(!spdn::Dungeon::quickslot.contains(ringX),
	      "the unequipped ring left the quickslot");
}

// Index 0 chosen while equipping a Ring that already has a quickslot: the
// artifact in the artifact slot is unequipped, the artifact in misc moves to
// the artifact slot, and the incoming ring keeps its own quickslot.
void testSwapWindowSelectArtifactSlot() {
	step("swap window: select artifact slot");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<OtherTestArtifact> artifactA =
		spd::makeRef<OtherTestArtifact>();
	const spd::Ref<TestArtifact> miscArtifact =
		spd::makeRef<TestArtifact>();
	const spd::Ref<rings::Ring> ringX = spd::makeRef<rings::Ring>();
	hero->belongings.artifact_ = artifactA;
	hero->belongings.misc_ = miscArtifact;
	hero->belongings.ring_ = ringX;

	const spd::Ref<rings::Ring> incoming = spd::makeRef<rings::Ring>();
	incoming->collect(&hero->belongings.backpack);
	spdn::Dungeon::quickslot.setSlot(2, incoming);

	const std::array<spd::Ref<items::KindofMisc>, 3> miscs = {
		artifactA, miscArtifact, ringX};
	const spd::Ref<items::KindofMisc::SwapWindow> wnd =
		spd::makeRef<items::KindofMisc::SwapWindow>(incoming, hero.get(),
		                                           miscs);
	wnd->onSelect(0);

	check(hero->belongings.artifact_.get() == miscArtifact.get(),
	      "the misc artifact moved into the artifact slot");
	check(hero->belongings.misc_.get() == incoming.get(),
	      "the incoming ring took the misc slot (ring slot was full)");
	check(hero->belongings.ring_.get() == ringX.get(),
	      "the ring slot is untouched");
	check(hero->belongings.backpack.contains(artifactA.get()),
	      "the unequipped artifact was collected");
	check(spdn::Dungeon::quickslot.getItem(2).get() == incoming.get(),
	      "the incoming ring kept its own quickslot");
}

// A cursed chosen item refuses to unequip: the incoming item goes back to the
// backpack and no slot changes.
void testSwapWindowCursedRefusal() {
	step("swap window: cursed refusal");
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<OtherTestArtifact> cursedArtifact =
		spd::makeRef<OtherTestArtifact>();
	cursedArtifact->cursed = true;
	cursedArtifact->cursedKnown = true;
	const spd::Ref<rings::Ring> ringX = spd::makeRef<rings::Ring>();
	hero->belongings.artifact_ = cursedArtifact;
	hero->belongings.ring_ = ringX;

	const spd::Ref<TestArtifact> incoming = spd::makeRef<TestArtifact>();
	incoming->collect(&hero->belongings.backpack);

	const std::array<spd::Ref<items::KindofMisc>, 3> miscs = {
		cursedArtifact, nullptr, ringX};
	const spd::Ref<items::KindofMisc::SwapWindow> wnd =
		spd::makeRef<items::KindofMisc::SwapWindow>(incoming, hero.get(),
		                                           miscs);
	wnd->onSelect(0);

	check(hero->belongings.artifact_.get() == cursedArtifact.get(),
	      "the cursed artifact stays equipped");
	check(hero->belongings.misc_ == nullptr,
	      "the incoming item did not take the misc slot");
	check(hero->belongings.backpack.contains(incoming.get()),
	      "the incoming item returned to the backpack");
}

// ---------------------------------------------------------------------------
// 4. ArcaneBombFuse::ignite/snuff
// ---------------------------------------------------------------------------

// Counts the effects-group emitters currently pouring.
int pouringEmitters(const spd::Ref<noosa::Group>& group) {
	int count = 0;
	for (int i = 0; i < group->length; ++i) {
		auto* const emitter =
			static_cast<noosa::particles::Emitter*>(group->get(i).get());
		if (emitter->on) {
			++count;
		}
	}
	return count;
}

void testArcaneBombGoo() {
	step("arcane bomb: goo pour/stop");
	resetWorld();
	const spd::Ref<TestLevel> level = installLevel();
	SceneFixture scene;
	spd::Ref<noosa::Group> effects = scene.scene->effects;

	// The bomb sits in a heap at cell 40, like Java's heap scan.
	const spd::Ref<bombs::ArcaneBomb> bomb =
		spd::makeRef<bombs::ArcaneBomb>();
	const spd::Ref<items::Heap> heap = level->drop(bomb, 40);
	check(heap != nullptr && heap->pos == 40, "the bomb is in a heap at 40");

	const spd::Ref<bombs::ArcaneBomb::ArcaneBombFuse> fuse =
		spd::makeRef<bombs::ArcaneBomb::ArcaneBombFuse>();
	fuse->ignite(*bomb);

	// The pour is delayed through the VFX actor: nothing yet, then one turn.
	checkEq(pouringEmitters(effects), 0,
	        "ignite only schedules the warning actor");
	actors::Actor::processOne();

	const int pouring = pouringEmitters(effects);
	check(pouring > 0, "the warning actor pours the goo emitters");
	check(effects->length >= pouring,
	      "every pouring emitter is attached to effects");

	// Spawn one particle from each pouring emitter: the factory is
	// GooParticle::FACTORY (the fuse's only pour), whose droplets are black
	// and fall with +50 acceleration.
	noosa::Game::elapsed = 0.05f;
	bool allGoo = true;
	for (int i = 0; i < effects->length; ++i) {
		auto* const emitter =
			static_cast<noosa::particles::Emitter*>(effects->get(i).get());
		if (!emitter->on) {
			continue;
		}
		emitter->update();
		if (emitter->length == 0) {
			allGoo = false;
			continue;
		}
		const auto* const particle = static_cast<spdn::effects::GooParticle*>(
			emitter->get(0).get());
		if (particle->acc.y != 50.0f || particle->rm != 0.0f ||
		    particle->gm != 0.0f || particle->bm != 0.0f) {
			allGoo = false;
		}
	}
	noosa::Game::elapsed = 0.0f;
	check(allGoo, "every poured emitter spawns black falling goo");

	// snuff() stops every poured emitter and clears the list.
	fuse->snuff();
	checkEq(pouringEmitters(effects), 0, "snuff stops every goo emitter");

	// A bomb held by no heap does not pour.
	const int membersBefore = effects->length;
	const spd::Ref<bombs::ArcaneBomb> looseBomb =
		spd::makeRef<bombs::ArcaneBomb>();
	const spd::Ref<bombs::ArcaneBomb::ArcaneBombFuse> looseFuse =
		spd::makeRef<bombs::ArcaneBomb::ArcaneBombFuse>();
	looseFuse->ignite(*looseBomb);
	actors::Actor::processOne();
	checkEq(effects->length, membersBefore,
	        "a bomb in no heap pours no goo");
	checkEq(pouringEmitters(effects), 0, "nothing is left pouring");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

}  // namespace

int main() {
	// WndOptions/SwapWindow need the pixel pipeline (test_wnd_options's
	// setup); the emitter tests only need the effects group.
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	spdn::sprites::ItemSpriteSheet::init(
		spd::makeRef<noosa::Texture>(
			spd::makeRef<noosa::Bitmap>(256, 512, 0u)),
		spd::makeRef<noosa::Texture>(
			spd::makeRef<noosa::Bitmap>(128, 64, 0u)));

	noosa::Game game(&sceneFactory, 480, 320);
	game.create();
	game.render();

	testArtifactCannotWearTwo();
	testArtifactVaultGate();
	testMiscRearrange();
	testMiscEquipFullReturnsFalse();
	testSwapWindowEnabled();
	testSwapWindowSelectRingSlot();
	testSwapWindowSelectArtifactSlot();
	testSwapWindowCursedRefusal();
	testArcaneBombGoo();

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave61 slots: all %d checks passed\n", g_checks);
	return 0;
}
