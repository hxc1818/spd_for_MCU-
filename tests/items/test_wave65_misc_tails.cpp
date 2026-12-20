// Wave 65 lane B tests: the misc source tails.
//
// WHAT THIS PINS
//  1. HornOfPlenty's food table with the real ported food classes: Pasty is
//     STARVING + HUNGRY/2 (two upgrades) and MeatPie is 2*STARVING + HUNGRY
//     (four more).
//  2. HornOfPlenty's Blandfruit selector branch (the one that used to refuse
//     as unported): a raw Blandfruit (null potionAttrib) is rejected without
//     feeding, a cooked one feeds and the stack splits.
//  3. Ghoul::act's Pushing tail: with a visible GhoulSprite the child spawn
//     schedules a Pushing actor instead of refusing.
//  4. HighGrass::trample's SandalsOfNature naturalism branch: an uncursed
//     Naturalism charges (level+1 scaling) and a cursed one does not.
//  5. CharSprite::onComplete(motion) calls GameScene::sortMobSprites(), which
//     re-sorts the live scene's mobs group by sprite bottom edge.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SandalsOfNature.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MeatPie.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Pasty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/HighGrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/tweeners/PosTweener.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace hero_ns = actors::hero;
namespace mobs = actors::mobs;
namespace items_ns = spdn::items;
namespace food_ns = items_ns::food;
namespace potions_ns = items_ns::potions;
namespace artifacts = items_ns::artifacts;
namespace levels = spdn::levels;
namespace features = levels::features;
namespace scenes = spdn::scenes;
namespace sprites = actors::sprites;
namespace wutils = spd::game::com::watabou::utils;
namespace noosa = spd::game::com::watabou::noosa;

const char* const kPushing =
	"com.shatteredpixel.shatteredpixeldungeon.effects.Pushing";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave65.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

actors::Char* heroProvider() {
	return spdn::Dungeon::hero.get();
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::depth = 1;
	scenes::GameScene::scene = nullptr;
	wutils::Random::resetGenerators();
}

// A fully open 9x9 floor plus an installed Hero.
struct Fixture {
	spd::Ref<TestLevel> level;
	spd::Ref<hero_ns::Hero> hero;

	Fixture() {
		resetWorld();
		level = spd::makeRef<TestLevel>();
		level->setSize(9, 9);
		level->map.assign(81, levels::Terrain::EMPTY);
		level->buildFlagMaps();
		level->heroFOV.assign(81, 0);
		level->visited.assign(81, 0);
		spdn::Dungeon::level = level;

		hero = spd::makeRef<hero_ns::Hero>();
		spdn::Dungeon::hero = hero;
		spdn::Dungeon::setHeroCharProvider(&heroProvider);
	}

	~Fixture() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 1;
		scenes::GameScene::scene = nullptr;
		wutils::Random::resetGenerators();
	}

	Fixture(const Fixture&) = delete;
	Fixture& operator=(const Fixture&) = delete;
};

// ---------------------------------------------------------------------------
// 1. HornOfPlenty's food table (real Pasty/MeatPie classes)
// ---------------------------------------------------------------------------

void testHornFoodTable() {
	resetWorld();
	artifacts::HornOfPlenty horn;
	checkEq(horn.level(), 0, "horn starts at level 0");

	// passiveBuff() spawns the nested recharge bound to this horn.
	const spd::Ref<artifacts::HornOfPlenty::hornRecharge> recharge =
		std::static_pointer_cast<artifacts::HornOfPlenty::hornRecharge>(
			horn.passiveBuff());
	check(recharge != nullptr && recharge->horn_ == &horn,
	      "passiveBuff spawns hornRecharge bound to its horn");

	// Pasty: 450 (STARVING) + 150 (HUNGRY/2) = 600 -> two upgrades.
	food_ns::Pasty pasty;
	horn.gainFoodValue(pasty);
	checkEq(horn.level(), 2, "Pasty yields two upgrades");

	// MeatPie: 900 (2*STARVING) + 300 (HUNGRY) = 1200 -> four more.
	food_ns::MeatPie pie;
	horn.gainFoodValue(pie);
	checkEq(horn.level(), 6, "MeatPie yields four more upgrades");
}

// ---------------------------------------------------------------------------
// 1b. HornOfPlenty's MagicImmune gate with the real ported buff
// ---------------------------------------------------------------------------

void testHornMagicImmune() {
	Fixture env;
	const spd::Ref<artifacts::HornOfPlenty> horn =
		spd::makeRef<artifacts::HornOfPlenty>();
	env.hero->belongings.misc_ = horn;

	// Equipped, uncharged: DROP/THROW/UNEQUIP + STORE.
	checkEq(horn->actions(env.hero.get()).size(), 4, "equipped horn actions");

	const spd::Ref<actors::buffs::MagicImmune> immune =
		actors::buffs::Buff::affect<actors::buffs::MagicImmune>(
			env.hero, kMagicImmune);
	check(immune != nullptr, "the real MagicImmune attaches");
	checkEq(horn->actions(env.hero.get()).size(), 3,
	        "MagicImmune suppresses the horn's SNACK/EAT/STORE extras");
	immune->detach();
	checkEq(horn->actions(env.hero.get()).size(), 4,
	        "detaching MagicImmune restores the extras");

	// STORE goes through the real WndBag.ItemSelector adapter; headless (no
	// GameScene) GameScene::selectItem returns null and nothing changes.
	horn->execute(env.hero.get(),
	              spd::String(artifacts::HornOfPlenty::AC_STORE));
	checkEq(horn->level(), 0, "STORE headless leaves the horn unchanged");
	// Item::execute parks the hero in the static curUser borrow; clear it so
	// the fixture's hero cannot dangle into the next test (curItem stays the
	// horn, exactly like Java after an action).
	horn->setCurrent(nullptr);
}

// ---------------------------------------------------------------------------
// 2. HornOfPlenty's Blandfruit selector branch
// ---------------------------------------------------------------------------

void testHornBlandfruitSelector() {
	Fixture env;
	artifacts::HornOfPlenty horn;

	// Raw Blandfruit: potionAttrib is null -> Java logs "reject", no feed.
	food_ns::Blandfruit raw;
	horn.onSelectFood(&raw);
	checkEq(horn.level(), 0, "raw Blandfruit is rejected, no upgrade");

	// Cooked: potionAttrib != null -> the ordinary feed path (450 energy ->
	// one upgrade), and a stack of two splits.
	food_ns::Blandfruit cooked;
	cooked.quantity(2);
	cooked.potionAttrib = spd::makeRef<potions_ns::PotionOfHealing>();
	horn.onSelectFood(&cooked);
	checkEq(horn.level(), 1, "cooked Blandfruit feeds one upgrade");
	checkEq(cooked.quantity(), 1, "the stored Blandfruit left the stack");
}

// ---------------------------------------------------------------------------
// 3. Ghoul::act's Pushing tail
// ---------------------------------------------------------------------------

void testGhoulPushing() {
	resetWorld();
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(9, 9);
	level->map.assign(81, levels::Terrain::EMPTY);
	level->buildFlagMaps();
	spdn::Dungeon::level = level;

	const spd::Ref<mobs::Ghoul> parent = spd::makeRef<mobs::Ghoul>();
	parent->pos = 40;
	level->mobs.add(parent);
	actors::Actor::add(parent);

	const spd::Ref<sprites::GhoulSprite> sprite =
		spd::makeRef<sprites::GhoulSprite>();
	static_cast<actors::Char&>(*parent).sprite = sprite.get();
	sprite->visible = true;

	wutils::Random::pushGenerator(0x65B);
	const bool acted = parent->act();
	wutils::Random::popGenerator();
	check(acted, "Ghoul::act returns Mob::act's result with a sprite");

	int pushing = 0;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::all()) {
		if (a != nullptr && a->javaClassName() != nullptr &&
		    std::strcmp(a->javaClassName(), kPushing) == 0) {
			++pushing;
		}
	}
	checkEq(pushing, 1, "a visible sprite schedules one Pushing");

	// The sprite is a local Ref; drop the back-reference before it dies.
	static_cast<actors::Char&>(*parent).sprite = nullptr;
}

// ---------------------------------------------------------------------------
// 4. HighGrass's SandalsOfNature naturalism branch
// ---------------------------------------------------------------------------

// Exposes Artifact's protected charge state for the assertions.
class TestSandals : public artifacts::SandalsOfNature {
public:
	int chargeNow() const { return charge_; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
};

void testHighGrassNaturalism() {
	Fixture env;
	const int pos = 40;
	env.hero->pos = pos;
	actors::Actor::add(env.hero);

	const spd::Ref<TestSandals> sandals = spd::makeRef<TestSandals>();
	sandals->level(1);
	const spd::Ref<artifacts::Artifact::ArtifactBuff> naturalism =
		sandals->passiveBuff();
	naturalism->attachTo(*env.hero);

	// Uncursed: naturalismLevel = level()+1 and charge() runs.
	// (3+2*1)/6 = 0.8333 over a 0.6 partial -> one charge.
	levels::Level::set(pos, levels::Terrain::HIGH_GRASS, env.level.get());
	sandals->setPartial(0.6f);
	wutils::Random::pushGenerator(0x51D);
	features::HighGrass::trample(*env.level, pos);
	wutils::Random::popGenerator();
	checkEq(env.level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "trample turns HIGH_GRASS into GRASS");
	checkEq(sandals->chargeNow(), 1, "Naturalism charges on uncursed grass");

	// Cursed: naturalismLevel = -1, and charge() is not called.
	levels::Level::set(pos, levels::Terrain::HIGH_GRASS, env.level.get());
	sandals->cursed = true;
	sandals->setPartial(0.0f);
	const int chargeBefore = sandals->chargeNow();
	wutils::Random::pushGenerator(0x51D);
	features::HighGrass::trample(*env.level, pos);
	wutils::Random::popGenerator();
	checkEq(sandals->chargeNow(), chargeBefore, "cursed Naturalism does not charge");
	check(sandals->partialNow() == 0.0f, "cursed Naturalism keeps partial 0");
}

// ---------------------------------------------------------------------------
// 5. CharSprite::onComplete(motion) sorts the mob sprites
// ---------------------------------------------------------------------------

// Exposes the protected motion field so a completed tween can be delivered.
class SortProbe : public sprites::CharSprite {
public:
	void armMotion() {
		motion = spd::makeRef<noosa::tweeners::PosTweener>(
			this, wutils::PointF(0.0f, 0.0f), 0.1f);
	}
	void completeMotion() { onComplete(motion.get()); }
};

void testCharSpriteSort() {
	resetWorld();
	const spd::Ref<scenes::GameScene> scene =
		spd::makeRef<scenes::GameScene>();
	scene->mobs = spd::makeRef<noosa::Group>();
	scenes::GameScene::scene = scene.get();

	const spd::Ref<sprites::CharSprite> high =
		spd::makeRef<sprites::CharSprite>();
	high->y = 90.0f;
	const spd::Ref<sprites::CharSprite> low =
		spd::makeRef<sprites::CharSprite>();
	low->y = 10.0f;
	scene->mobs->add(high);
	scene->mobs->add(low);
	check(scene->mobs->get(0).get() == high.get(), "mobs start unsorted");

	SortProbe probe;
	probe.armMotion();
	probe.completeMotion();

	check(scene->mobs->get(0).get() == low.get(),
	      "CharSprite::onComplete(motion) sorts the mob sprites");

	scenes::GameScene::scene = nullptr;
}

}  // namespace

int main() {
	testHornFoodTable();
	testHornMagicImmune();
	testHornBlandfruitSelector();
	testGhoulPushing();
	testHighGrassNaturalism();
	testCharSpriteSort();

	if (g_failures == 0) {
		std::printf("test_wave65_misc_tails: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave65_misc_tails: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
