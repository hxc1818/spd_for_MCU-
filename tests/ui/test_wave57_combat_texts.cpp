// Wave 57 lane C tests: hero sprite armor tier and combat status texts.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. HeroSprite::updateArmor() slices Hero::tier(): the idle/run tables sit on
//     the equipped armor's band of tiers() (not band 0), and re-dressing at
//     tier 0 rebuilds every table on the first band.
//  2. Char::attack()'s Preparation KO tail: after the KO the defender's sprite
//     gets the NEGATIVE "assassinated" status line (and the floating damage
//     line for the hit before it).
//  3. Char::damage()'s floating damage icon: a Burning-class source pushes the
//     BURNING icon with the NEGATIVE colour and the damage number, and the
//     tracked hit/miss reason is consumed.
//
// The status lines are read through a recording CharSprite (showStatus /
// showStatusWithIcon are virtual, as in Java), so the assertions are on the
// exact text/colour/icon Java passes, not on a headless no-op.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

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

void checkInt(int32_t got, int32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what,
		             static_cast<int>(got), static_cast<int>(want));
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-6f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave57 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

// Minimal concrete Level: setSize() fills every array the combat paths read.
class Wave57TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.wave57.TestLevel";
	}
};

}  // namespace levels

namespace actors {

class Wave57TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.wave57.TestChar";
	}
};

namespace buffs {

// Claims any dotted Java name (the -fno-rtti class identity), so the buff
// queries that Java answers with instanceof can be exercised.
class Wave57NamedBuff : public Buff {
public:
	explicit Wave57NamedBuff(const char* name) : name_(name) {}
	const char* javaClassName() const override { return name_; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name_) == 0 || Buff::isInstanceOf(n);
	}

private:
	const char* name_;
};

}  // namespace buffs

namespace sprites {

// Records the status lines Char pushes. showStatus/showStatusWithIcon are
// virtual in the port (Java's are), so this is a real override; the drawing
// tails the combat path also calls are stubbed out.
class Wave57RecordingSprite : public CharSprite {
public:
	struct Call {
		int color;
		std::string text;
		int icon;
		bool withIcon;
	};

	std::vector<Call> calls;

	void showStatus(int color, const spd::String& text) override {
		calls.push_back(Call{color, std::string(text.c_str()), 0, false});
	}
	void showStatusWithIcon(int color, const spd::String& text,
	                        int icon) override {
		calls.push_back(Call{color, std::string(text.c_str()), icon, true});
	}

	void bloodBurstA(const watabou::utils::PointF& from, int damage) override {
		(void)from;
		(void)damage;
	}
	void die() override {}

	const Call& last() const {
		static const Call kNone{0, std::string(), 0, false};
		return calls.empty() ? kNone : calls.back();
	}
	bool sawStatus(const char* text, int color) const {
		for (const Call& call : calls) {
			if (call.text == text && call.color == color) {
				return true;
			}
		}
		return false;
	}
};

// Exposes the protected animation slots updateArmor() rebuilds.
class Wave57HeroSprite : public HeroSprite {
public:
	spd::Ref<watabou::noosa::MovieClip::Animation> idleAnim() const {
		return idle_;
	}
	spd::Ref<watabou::noosa::MovieClip::Animation> runAnim() const {
		return run_;
	}
};

}  // namespace sprites
}  // namespace actors

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace dungeon = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = dungeon::actors;
namespace buffs = dungeon::actors::buffs;
namespace effects = dungeon::effects;
namespace hero_ns = dungeon::actors::hero;
namespace levels = dungeon::levels;
namespace sprites = dungeon::actors::sprites;
namespace noosa = spd::game::com::watabou::noosa;
namespace wutils = spd::game::com::watabou::utils;

using actors::Char;

// Dungeon::HeroCharProvider is a plain function pointer, so the hero under
// test is held in a file-scope pointer (the same pattern as tests/buffs).
hero_ns::Hero* g_heroForProvider = nullptr;

Char* heroCharProvider() {
	return g_heroForProvider;
}

// A blank world: one level, one hero, no scene.
struct World {
	spd::Ref<levels::Wave57TestLevel> level;
	spd::Ref<hero_ns::Hero> hero;

	World() {
		dungeon::Dungeon::setHeroCharProvider(nullptr);
		dungeon::Dungeon::hero = nullptr;
		dungeon::Dungeon::level = nullptr;
		actors::Actor::clear();

		level = spd::makeRef<levels::Wave57TestLevel>();
		level->setSize(11, 11);
		dungeon::Dungeon::level = level;

		hero = spd::makeRef<hero_ns::Hero>();
		hero->pos = 40;
		hero->HP = 100;
		hero->HT = 100;
		dungeon::Dungeon::hero = hero;
		g_heroForProvider = hero.get();
		dungeon::Dungeon::setHeroCharProvider(&heroCharProvider);
	}
	~World() {
		dungeon::Dungeon::setHeroCharProvider(nullptr);
		g_heroForProvider = nullptr;
		dungeon::Dungeon::hero = nullptr;
		dungeon::Dungeon::level = nullptr;
		actors::Actor::clear();
	}
};

spd::Ref<actors::Wave57TestChar> makeChar(int32_t pos) {
	spd::Ref<actors::Wave57TestChar> ch =
		spd::makeRef<actors::Wave57TestChar>();
	ch->pos = pos;
	ch->HP = ch->HT = 100;
	return ch;
}

void checkRect(const wutils::RectF& got, const wutils::RectF& want,
               const char* what) {
	checkNear(got.left, want.left, what);
	checkNear(got.top, want.top, what);
	checkNear(got.right, want.right, what);
	checkNear(got.bottom, want.bottom, what);
}

// 1. HeroSprite::updateArmor() slices Hero::tier().
void testTierFilmSlice(World& world) {
	hero_ns::Hero& hero = *world.hero;
	hero.belongings.armor_ = spd::makeRef<dungeon::items::armor::Armor>(3);
	checkInt(hero.tier(), 3, "Hero::tier() reads the equipped armor's tier");

	sprites::Wave57HeroSprite sprite;
	check(sprite.idleAnim() != nullptr && !sprite.idleAnim()->frames.empty(),
	      "the hero has an idle animation");
	check(sprite.runAnim() != nullptr && !sprite.runAnim()->frames.empty(),
	      "the hero has a run animation");

	// The exact slice updateArmor() must build for tier 3: the atlas constructor
	// slices band 3 of tiers() into FRAME_WIDTH cells. Deriving the expectation
	// from tiers() keeps the check independent of the loaded sheet (real width
	// or the headless fallback).
	const noosa::TextureFilm tier3(sprites::HeroSprite::tiers(), 3,
	                               sprites::HeroSprite::FRAME_WIDTH,
	                               sprites::HeroSprite::FRAME_HEIGHT);
	const wutils::RectF* const band3 = tier3.get(0);
	check(band3 != nullptr, "tiers() has a band 3");
	if (band3 != nullptr && sprite.idleAnim() != nullptr &&
	    !sprite.idleAnim()->frames.empty()) {
		// idle.frames( film, 0, 0, 0, 1, 0, 0, 1, 1 ): frame 0 is film id 0.
		checkRect(sprite.idleAnim()->frames[0], *band3,
		          "updateArmor slices Hero::tier()'s band (idle frame 0)");
	}
	if (sprite.runAnim() != nullptr && !sprite.runAnim()->frames.empty()) {
		// run.frames( film, 2, 3, 4, 5, 6, 7 ): frame 0 is film id 2.
		const wutils::RectF* const runCell = tier3.get(2);
		if (runCell != nullptr) {
			checkRect(sprite.runAnim()->frames[0], *runCell,
			          "updateArmor slices Hero::tier()'s band (run frame 2)");
		}
	}

	// Re-dressing with no armor rebuilds every table on band 0 -- the tier is
	// read per updateArmor call, not captured once.
	hero.belongings.armor_ = nullptr;
	checkInt(hero.tier(), 0, "Hero::tier() is 0 without armor");
	sprite.updateArmor();
	const noosa::TextureFilm tier0(sprites::HeroSprite::tiers(), 0,
	                               sprites::HeroSprite::FRAME_WIDTH,
	                               sprites::HeroSprite::FRAME_HEIGHT);
	if (tier0.get(0) != nullptr && sprite.idleAnim() != nullptr &&
	    !sprite.idleAnim()->frames.empty()) {
		checkRect(sprite.idleAnim()->frames[0], *tier0.get(0),
		          "updateArmor re-slices band 0 after unequipping");
	}
	check(tier3.texHeight() == tier0.texHeight() && band3 != nullptr &&
	          tier0.get(0) != nullptr &&
	          band3->top > tier0.get(0)->top,
	      "tier 3 sits below tier 0 on the film");

	// The sprite is about to die; the hero must not keep the back-reference.
	hero.sprite = nullptr;
}

// 2. Char::attack()'s Preparation KO tail pushes the assassinated status.
void testAssassinatedStatus() {
	const spd::Ref<actors::Wave57TestChar> attacker = makeChar(0);
	attacker->invisible = 1;  // a surprise attack always hits
	const spd::Ref<actors::Wave57TestChar> defender = makeChar(1);
	defender->HP = 2;
	defender->HT = 100;
	// The KO branch requires enemy.alignment != alignment.
	defender->alignment = Char::Alignment::ENEMY;

	const spd::Ref<sprites::Wave57RecordingSprite> sprite =
		spd::makeRef<sprites::Wave57RecordingSprite>();
	sprite->link(*defender);

	// turnsInvis 0 is still AttackLevel.LVL_1, whose KO threshold (no talent)
	// is 3% of max HP: 1/100 after the hit is below it.
	const spd::Ref<buffs::Preparation> prep =
		spd::makeRef<buffs::Preparation>();
	check(prep->attachTo(*attacker), "Preparation attaches to the attacker");

	check(attacker->attack(defender.get()),
	      "the prepared surprise attack lands");
	checkInt(defender->HP, 0, "the Preparation KO zeroes the defender's HP");
	check(sprite->sawStatus("assassinated", sprites::CharSprite::NEGATIVE),
	      "the KO pushes the NEGATIVE assassinated status line");

	// The hit's floating damage line came first (base damageRoll 1, scaled by
	// Preparation's 10% bonus and rounded back to 1).
	bool sawDamage = false;
	for (const sprites::Wave57RecordingSprite::Call& call : sprite->calls) {
		if (call.withIcon && call.text == "1" &&
		    call.color == sprites::CharSprite::NEGATIVE) {
			sawDamage = true;
		}
	}
	check(sawDamage, "the hit pushed its floating damage line first");
}

// 3. Char::damage()'s floating damage icon for a typed source.
void testFloatingDamageIcon() {
	const spd::Ref<actors::Wave57TestChar> victim = makeChar(3);
	const spd::Ref<sprites::Wave57RecordingSprite> sprite =
		spd::makeRef<sprites::Wave57RecordingSprite>();
	sprite->link(*victim);

	const char* const kBurningName =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
	const spd::Ref<buffs::Wave57NamedBuff> burning =
		spd::makeRef<buffs::Wave57NamedBuff>(kBurningName);
	check(burning->attachTo(*victim), "the Burning-class buff attaches");

	victim->damage(6, Char::DamageSource(*burning));

	check(sprite->last().withIcon, "damage() pushes an icon status line");
	checkInt(sprite->last().icon, effects::FloatingText::BURNING,
	         "a Burning source uses the BURNING icon");
	checkInt(sprite->last().color, sprites::CharSprite::NEGATIVE,
	         "damage numbers are NEGATIVE");
	check(sprite->last().text == "6", "the floating number is the damage");
	checkInt(victim->HP, 94, "the damage reached HP");
	checkInt(Char::hitMissIconForTest(), -1,
	         "damage() consumes the tracked hit/miss reason");

	burning->detach();
}

}  // namespace

int main() {
	// The headless defaults the sprite maths relies on.
	noosa::Camera::main = nullptr;
	dungeon::scenes::PixelScene::defaultZoom = 1.0f;
	noosa::Game::elapsed = 0.0f;

	World world;
	testTierFilmSlice(world);
	testAssassinatedStatus();
	testFloatingDamageIcon();

	if (g_failures == 0) {
		std::printf("OK: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "%d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
