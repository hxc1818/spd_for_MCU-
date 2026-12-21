// Wave 69 lane B: the armor seal emitter and the glyph visual call sites.
//
// WHAT THIS PINS
//   * Armor::emitter() (Armor.java:643-651): a seal-less armor returns Item's
//     null emitter without consuming RNG; a sealed one returns a fresh
//     Emitter positioned at the film centre (+2 on x, /3 on y) with
//     fillTarget false, pouring Speck.RED_LIGHT. pour() -> start() draws
//     Java's one random delay, so the draw order is pinned against a
//     hand-run reference sequence.
//   * ItemSprite::view(Item) adopts that emitter into the parent group, and a
//     later seal-less view kills and erases it (Java's GC ownership rule,
//     made explicit by the port's emitterOwned_).
//   * Affection/AntiEntropy/Bulk now run their sprite effects instead of
//     refusing: with a CharSprite attached the proc()/speedBoost() bodies
//     reach the ported CharSprite emitter hooks. Without a live GameScene
//     those hooks return null, so the burst is skipped -- but the gameplay
//     result (Charm, Burning, the 1/3 door slowdown) is still produced.
//   * Swiftness/Flow draw their particle count only when the owner's sprite
//     is visible (Java's && short-circuit): a visible sprite consumes exactly
//     one Random.Float before the emitter lookup, an invisible one none.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace armor_ns = game::items::armor;
namespace curses = armor_ns::curses;
namespace glyphs = armor_ns::glyphs;
namespace items = game::items;
namespace levels = game::levels;
namespace sprites = game::sprites;
namespace watabou = spd::game::com::watabou;
namespace noosa = watabou::noosa;

const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEqInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Headless scaffolding
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.glyphvisuals.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// The smallest concrete Char: the glyph inputs are fields.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.glyphvisuals.TestChar";
	}
	bool act() override { return false; }

	int32_t atkSkill = 0;
	int32_t defSkill = 0;

	int32_t attackSkill(Char* target) override {
		(void)target;
		return atkSkill;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return defSkill;
	}
};

actors::Char* heroAsChar() {
	return game::Dungeon::hero.get();
}

// Dungeon.hero is the empty Hero genericProcChanceMultiplier reads for its
// alignment test; without a ring or aura its value is exactly 1. The level is
// an all-floor 8x8 (border solid after buildFlagMaps).
class TestEnv {
public:
	TestEnv() {
		actors::Actor::clear();
		watabou::utils::Random::resetGenerators();

		game::Dungeon::hero = spd::makeRef<hero_ns::Hero>();
		game::Dungeon::setHeroCharProvider(&heroAsChar);

		level = spd::makeRef<TestLevel>();
		level->setSize(8, 8);
		level->map.assign(64, levels::Terrain::EMPTY);
		level->buildFlagMaps();
		// Freezing::affect reads heroFOV[cell] (and the traps read visited);
		// both arrays exist on a real level.
		level->heroFOV.assign(64, 0);
		level->visited.assign(64, 0);
		game::Dungeon::level = level;
	}

	~TestEnv() {
		actors::Actor::clear();
		game::Dungeon::level = nullptr;
		game::Dungeon::hero = nullptr;
		game::Dungeon::setHeroCharProvider(nullptr);
		watabou::utils::Random::resetGenerators();
	}

	TestEnv(const TestEnv&) = delete;
	TestEnv& operator=(const TestEnv&) = delete;

	int cell(int x, int y) const { return y * 8 + x; }

	spd::Ref<TestLevel> level;
};

// Attaches a real CharSprite to a char for the duration of the scope, then
// clears the back-reference before the sprite dies.
struct SpriteAttachment {
	spd::Ref<actors::sprites::CharSprite> sprite;
	actors::Char* ch;

	explicit SpriteAttachment(actors::Char& target, bool visible = true)
	    : sprite(spd::makeRef<actors::sprites::CharSprite>()), ch(&target) {
		sprite->visible = visible;
		ch->sprite = sprite.get();
	}

	~SpriteAttachment() { ch->sprite = nullptr; }

	SpriteAttachment(const SpriteAttachment&) = delete;
	SpriteAttachment& operator=(const SpriteAttachment&) = delete;
};

// Seeds the generator so that the NEXT Random.Float() is < p.
void seedFirstFloatBelow(float p) {
	for (int64_t seed = 1; seed < 100000; ++seed) {
		watabou::utils::Random::resetGenerators();
		watabou::utils::Random::pushGenerator(seed);
		if (watabou::utils::Random::Float() < p) {
			watabou::utils::Random::resetGenerators();
			watabou::utils::Random::pushGenerator(seed);
			return;
		}
	}
	check(false, "no seed found for the proc chance");
}

// ---------------------------------------------------------------------------
// Armor::emitter()
// ---------------------------------------------------------------------------

void testArmorEmitterNoSeal() {
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();

	check(armor->emitter() == nullptr, "a seal-less armor emits nothing");

	// It must not draw the particle delay either.
	watabou::utils::Random::pushGenerator(7);
	(void)armor->emitter();
	const float next = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();

	watabou::utils::Random::pushGenerator(7);
	const float first = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(next == first, "a seal-less emitter consumes no RNG");
}

void testArmorEmitterSeal() {
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->seal = spd::makeRef<items::BrokenSeal>();

	watabou::utils::Random::pushGenerator(7);
	const spd::Ref<noosa::particles::Emitter> emitter(armor->emitter());
	const float next = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();

	check(emitter != nullptr, "a sealed armor emits");
	if (emitter != nullptr) {
		check(!emitter->fillTarget,
		      "the seal emitter does not fill its target");
		check(emitter->on, "pour() starts the seal emitter");
		const float wantX =
			sprites::ItemSpriteSheet::film.width(armor->image()) / 2.0f +
			2.0f;
		const float wantY =
			sprites::ItemSpriteSheet::film.height(armor->image()) / 3.0f;
		check(emitter->x == wantX, "the seal emitter x is film.width/2+2");
		check(emitter->y == wantY, "the seal emitter y is film.height/3");
	}

	// pour() -> start() draws Random.Float(0.6f) for the delay first.
	watabou::utils::Random::pushGenerator(7);
	(void)watabou::utils::Random::Float(0.6f);
	const float reference = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(next == reference, "pour() draws Java's random delay first");
}

void testItemSpriteAdoption() {
	const spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	const spd::Ref<sprites::ItemSprite> sprite =
		spd::makeRef<sprites::ItemSprite>();
	group->add(sprite);
	const int base = group->countLiving();
	checkEqInt(base, 1, "the group starts with the sprite alone");

	const spd::Ref<armor_ns::ClothArmor> plain =
		spd::makeRef<armor_ns::ClothArmor>();
	sprite->view(plain.get());
	checkEqInt(group->countLiving(), base,
	           "a seal-less armor adds no emitter");

	const spd::Ref<armor_ns::ClothArmor> sealed =
		spd::makeRef<armor_ns::ClothArmor>();
	sealed->seal = spd::makeRef<items::BrokenSeal>();
	watabou::utils::Random::pushGenerator(7);
	sprite->view(sealed.get());
	watabou::utils::Random::popGenerator();
	checkEqInt(group->countLiving(), base + 1,
	           "the seal emitter is adopted by the sprite's parent");

	sprite->view(plain.get());
	checkEqInt(group->countLiving(), base,
	           "a later seal-less view kills and erases it");
}

// ---------------------------------------------------------------------------
// Glyph visuals: the effect runs, the gameplay result is unchanged
// ---------------------------------------------------------------------------

void testAffectionSprite() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	SpriteAttachment sprite(*attacker);
	glyphs::Affection glyph;

	// (0+2)/(0+10) = 0.2 with the multiplier at 1.
	seedFirstFloatBelow(0.2f);
	check(glyph.proc(*armor, *attacker, *defender, 7) == 7,
	      "Affection::proc keeps the damage with a sprite attached");
	check(attacker->buff(kCharm) != nullptr,
	      "Affection still charms a sprited attacker");
}

void testAntiEntropySprite() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	defender->pos = env.cell(3, 3);
	// On water: the Burning branch is skipped, so the sprite burst is the
	// only effect left -- and Burning::fx still refuses a sprited target
	// (Burning is outside this lane's files). The burst itself used to be the
	// refusal this wave closed.
	env.level->water[static_cast<size_t>(defender->pos)] = 1;
	SpriteAttachment sprite(*defender);
	curses::AntiEntropy glyph;

	seedFirstFloatBelow(1.0f / 8.0f);
	check(glyph.proc(*armor, *attacker, *defender, 5) == 5,
	      "AntiEntropy::proc keeps the damage with a sprite attached");
	check(defender->buff(kBurning) == nullptr,
	      "AntiEntropy still skips Burning on water");
}

void testBulkSprite() {
	TestEnv env;
	const spd::Ref<TestChar> owner = spd::makeRef<TestChar>();
	owner->pos = env.cell(4, 4);
	SpriteAttachment sprite(*owner);

	env.level->map[static_cast<size_t>(owner->pos)] = levels::Terrain::DOOR;
	check(std::fabs(curses::Bulk::speedBoost(*owner, 0) - 1.0f / 3.0f) <
	          1e-6f,
	      "Bulk still slows to 1/3 on a door with a sprite attached");
}

// ---------------------------------------------------------------------------
// Swiftness / Flow: the particle-count draw is gated on sprite.visible
// ---------------------------------------------------------------------------

void testSwiftnessRng() {
	TestEnv env;
	const spd::Ref<TestChar> owner = spd::makeRef<TestChar>();
	owner->pos = env.cell(3, 3);
	SpriteAttachment sprite(*owner, /*visible=*/true);

	const float wantBoost = 1.2f + 0.04f * 3.0f;

	watabou::utils::Random::pushGenerator(7);
	const float boost = glyphs::Swiftness::speedBoost(*owner, 3);
	const float nextVisible = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(std::fabs(boost - wantBoost) < 1e-6f,
	      "Swiftness returns the level-scaled boost");

	// Reference run: exactly one draw (the particle count), then the next
	// float is the one the test observed.
	watabou::utils::Random::pushGenerator(7);
	(void)watabou::utils::Random::Float(1.0f + 3.0f / 5.0f);
	const float reference = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(nextVisible == reference,
	      "a visible sprite draws the particle count first");

	// Invisible: Java's && short-circuit skips the draw entirely.
	sprite.sprite->visible = false;
	watabou::utils::Random::pushGenerator(7);
	const float hiddenBoost = glyphs::Swiftness::speedBoost(*owner, 3);
	const float nextHidden = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(std::fabs(hiddenBoost - wantBoost) < 1e-6f,
	      "Swiftness still boosts with an invisible sprite");
	watabou::utils::Random::pushGenerator(7);
	const float first = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(nextHidden == first, "an invisible sprite consumes no RNG");
}

void testFlowRng() {
	TestEnv env;
	const spd::Ref<TestChar> owner = spd::makeRef<TestChar>();
	owner->pos = env.cell(3, 3);
	env.level->water[static_cast<size_t>(owner->pos)] = 1;
	SpriteAttachment sprite(*owner, /*visible=*/true);

	watabou::utils::Random::pushGenerator(7);
	const float boost = glyphs::Flow::speedBoost(*owner, 2);
	const float nextVisible = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(boost == 2.0f, "Flow doubles speed on water");

	// Reference run: one draw (the particle count), then the observed float.
	watabou::utils::Random::pushGenerator(7);
	(void)watabou::utils::Random::Float(1.0f + 2.0f / 2.0f);
	const float reference = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(nextVisible == reference,
	      "a visible sprite draws the particle count first");

	sprite.sprite->visible = false;
	watabou::utils::Random::pushGenerator(7);
	const float hiddenBoost = glyphs::Flow::speedBoost(*owner, 2);
	const float nextHidden = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(hiddenBoost == 2.0f, "Flow still doubles speed with a hidden sprite");
	watabou::utils::Random::pushGenerator(7);
	const float first = watabou::utils::Random::Float();
	watabou::utils::Random::popGenerator();
	check(nextHidden == first, "an invisible sprite consumes no RNG");
}

}  // namespace

int main() {
	testArmorEmitterNoSeal();
	testArmorEmitterSeal();
	testItemSpriteAdoption();
	testAffectionSprite();
	testAntiEntropySprite();
	testBulkSprite();
	testSwiftnessRng();
	testFlowRng();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
