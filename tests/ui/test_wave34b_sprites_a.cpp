// Tests for the wave 34B A-M sprite port.
//
// WHAT THIS PINS
//  1. Every simple sprite's animation table: fps (delay), loop flag, frame
//     count and the per-colour frame offset (frame ids are exact; the UVs come
//     from the headless placeholder film).
//  2. zap/run clones are distinct Animation objects with the same frames.
//  3. blood() colours of the variants.
//  4. DM300's enraged/normal charge state rebuilds idle and sets up
//     charge/zap/die only once.
//  5. CrystalSpireSprite.updateIdle() picks the frame from HP percent.
//  6. CrystalWispSprite's sine bob and shadow offset.
//  7. GhoulSprite's crumple/die frame rewrite and the PARALYSED unpause.
//  8. MimicSprite hiding, the stealthy-mimic variant and visibleOutOfFFOV.
//  9. HeroSprite over a real Dungeon.hero/level: animation table, link,
//     read()'s callback, sprint()'s delay, tiers()/avatar().
// 10. GooSprite's pump state machine and MirrorSprite's tier rebuild.

#include <cmath>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AlbinoSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BlacksmithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CausticSlimeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalGuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalSpireSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalWispSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM100Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM200Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM300Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/EyeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FistSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalCoreSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollExileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSapperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollTricksterSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GooSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GreatCrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GuardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HermitCrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ImpSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/LotusSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MimicSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MirrorSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

using spd::Ref;
using spd::makeRef;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Mimic;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Mob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::utils::Callback;

namespace sprites =
    spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites;
namespace hero =
    spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero;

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
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Minimal concrete Level: setSize() fills the arrays the sprite maths reads.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave34bLevel";
	}
};

class TestMob : public Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave34bMob";
	}
};

class TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.Wave34bChar";
	}
};

// Dungeon::HeroCharProvider is a plain function pointer, so the hero under
// test is held in a file-scope pointer (same pattern as tests/buffs).
Hero* g_heroForProvider = nullptr;

Char* heroCharProvider() {
	return g_heroForProvider;
}

Ref<TestLevel> installLevel(int width, int height) {
	Ref<TestLevel> level = makeRef<TestLevel>();
	level->setSize(width, height);
	Dungeon::level = level;
	return level;
}

// Exposes the protected/private sprite state a test needs to read.
template <class T>
class Probe : public T {
public:
	using T::T;

	Ref<MovieClip::Animation> idleAnim() const { return this->idle_; }
	Ref<MovieClip::Animation> runAnim() const { return this->run_; }
	Ref<MovieClip::Animation> attackAnim() const { return this->attack_; }
	Ref<MovieClip::Animation> operateAnim() const { return this->operate_; }
	Ref<MovieClip::Animation> zapAnim() const { return this->zap_; }
	Ref<MovieClip::Animation> dieAnim() const { return this->die_; }
	Ref<MovieClip::Animation> currentAnim() const { return this->curAnim; }
	Ref<Callback> animCallbackRef() const { return this->animCallback; }
	float shadowOffsetValue() const { return this->shadowOffset; }
	float perspectiveRaiseValue() const { return this->perspectiveRaise; }
};

// The headless film has 128 columns, so frame id `n` (< 128) sits at
// left = n / 128 in the placeholder sheet.
constexpr float kCell = 1.0f / 128.0f;

void checkAnimation(const Ref<MovieClip::Animation>& anim, int fps, bool looped,
                    int frameCount, const char* what) {
	++g_checks;
	if (anim == nullptr) {
		std::fprintf(stderr, "FAIL: %s (null animation)\n", what);
		++g_failures;
		return;
	}
	bool ok = anim->looped == looped &&
	          static_cast<int>(anim->frames.size()) == frameCount;
	if (fps == 0) {
		ok = ok && std::isinf(anim->delay);
	} else {
		const float want = 1.0f / static_cast<float>(fps);
		const float diff = anim->delay - want;
		ok = ok && (diff < 0 ? -diff : diff) <= 1e-6f;
	}
	if (!ok) {
		std::fprintf(stderr,
		             "FAIL: %s (fps %d, looped %d, %d frames, delay %f)\n",
		             what, fps, anim->looped ? 1 : 0,
		             static_cast<int>(anim->frames.size()),
		             static_cast<double>(anim->delay));
		++g_failures;
	}
}

void checkFirstFrameId(const Ref<MovieClip::Animation>& anim, int id,
                       const char* what) {
	++g_checks;
	if (anim == nullptr || anim->frames.empty()) {
		std::fprintf(stderr, "FAIL: %s (empty animation)\n", what);
		++g_failures;
		return;
	}
	const float want = static_cast<float>(id % 128) * kCell;
	const float diff = anim->frames[0].left - want;
	if ((diff < 0 ? -diff : diff) > 1e-6f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(anim->frames[0].left),
		             static_cast<double>(want));
		++g_failures;
	}
}

}  // namespace

int main() {
	Game::elapsed = 0.0f;
	Game::timeTotal = 0.0f;

	// -------------------------------------- 1: simple animation tables
	{
		Probe<sprites::BatSprite> bat;
		checkAnimation(bat.idleAnim(), 8, true, 2, "Bat idle");
		checkAnimation(bat.runAnim(), 12, true, 2, "Bat run");
		checkAnimation(bat.attackAnim(), 12, false, 4, "Bat attack");
		checkAnimation(bat.dieAnim(), 12, false, 3, "Bat die");
		check(bat.currentAnim() == bat.idleAnim(),
		      "Bat plays idle on construction");
		check(bat.idleAnim()->frames[0].left != bat.idleAnim()->frames[1].left,
		      "Bat idle frames are distinct ids");

		Probe<sprites::AlbinoSprite> albino;
		checkAnimation(albino.idleAnim(), 2, true, 4, "Albino idle");
		checkFirstFrameId(albino.idleAnim(), 16, "Albino idle starts at 16");

		Probe<sprites::CrabSprite> crab;
		checkAnimation(crab.idleAnim(), 5, true, 4, "Crab idle");
		check(crab.blood() == 0xFFFFEA80, "Crab blood is Java's pale yellow");
	}

	// -------------------------------------- 2: per-variant frame offsets
	{
		Probe<sprites::CausticSlimeSprite> slime;
		checkFirstFrameId(slime.idleAnim(), 9, "CausticSlime offset 9");

		Probe<sprites::GreatCrabSprite> great;
		checkFirstFrameId(great.idleAnim(), 32, "GreatCrab offset 32");

		Probe<sprites::HermitCrabSprite> hermit;
		checkFirstFrameId(hermit.idleAnim(), 16, "HermitCrab offset 16");

		Probe<sprites::GnollTricksterSprite> trickster;
		checkFirstFrameId(trickster.idleAnim(), 42, "GnollTrickster offset 42");

		Probe<sprites::GnollExileSprite> exile;
		checkFirstFrameId(exile.idleAnim(), 21, "GnollExile offset 21");

		Probe<sprites::GnollSprite> gnoll;
		checkFirstFrameId(gnoll.idleAnim(), 0, "Gnoll offset 0");
	}

	// -------------------------------------- 3: DM variants and clones
	{
		Probe<sprites::DM100Sprite> dm100;
		Probe<sprites::DM100Sprite::Vault> vault100;
		checkAnimation(dm100.idleAnim(), 1, true, 2, "DM100 idle");
		checkFirstFrameId(dm100.idleAnim(), 0, "DM100 offset 0");
		checkFirstFrameId(vault100.idleAnim(), 16, "DM100 Vault offset 16");
		check(dm100.zapAnim() != dm100.attackAnim(),
		      "DM100 zap is a distinct Animation");

		Probe<sprites::DM200Sprite::Vault> vault200;
		checkFirstFrameId(vault200.idleAnim(), 24, "DM200 Vault offset 24");

		Probe<sprites::GnollSapperSprite> sapper;
		check(sapper.zapAnim() != sapper.attackAnim(),
		      "GnollSapper zap is a clone object");
		check(sapper.zapAnim()->frames.size() ==
		          sapper.attackAnim()->frames.size(),
		      "GnollSapper zap copies the attack frames");
		sapper.play(sapper.zapAnim());
		check(sapper.currentAnim() == sapper.zapAnim(), "zap is playing");
		sapper.onComplete(*sapper.zapAnim());
		check(sapper.currentAnim() == sapper.idleAnim(),
		      "the zap completion returns to idle");
	}

	// -------------------------------------- 4: DM300 charge state
	{
		Probe<sprites::DM300Sprite> dm300;
		checkAnimation(dm300.idleAnim(), 10, true, 2, "DM300 idle");
		const Ref<MovieClip::Animation> zapBefore = dm300.zapAnim();

		dm300.updateChargeState(true);
		checkAnimation(dm300.idleAnim(), 15, true, 2, "DM300 enraged idle");
		checkFirstFrameId(dm300.idleAnim(), 10, "DM300 enraged offset 10");
		check(dm300.zapAnim() == zapBefore,
		      "updateChargeState sets zap up only once");

		dm300.updateChargeState(false);
		checkAnimation(dm300.idleAnim(), 10, true, 2, "DM300 normal idle again");
		checkFirstFrameId(dm300.idleAnim(), 0, "DM300 normal offset 0");
		check(dm300.zapAnim() == zapBefore, "zap survives the state swap");
	}

	// -------------------------------------- 5: CrystalSpire HP thresholds
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<TestMob> mob = makeRef<TestMob>();
		mob->HT = 100;
		mob->HP = 100;

		Probe<sprites::CrystalSpireSprite::Blue> spire;
		spire.ch = mob.get();
		spire.updateIdle();
		checkFirstFrameId(spire.idleAnim(), 0, "spire full HP frame 0");

		mob->HP = 80;  // 0.8: between 0.67 and 0.9
		spire.updateIdle();
		checkFirstFrameId(spire.idleAnim(), 1, "spire 80% HP frame 1");

		mob->HP = 50;  // 0.5: between 0.33 and 0.67
		spire.updateIdle();
		checkFirstFrameId(spire.idleAnim(), 2, "spire 50% HP frame 2");

		mob->HP = 10;  // below 0.33
		spire.updateIdle();
		checkFirstFrameId(spire.idleAnim(), 3, "spire 10% HP frame 3");

		// turnTo() is deliberately a no-op.
		spire.flipHorizontal = true;
		spire.turnTo(0, 99);
		check(spire.flipHorizontal, "CrystalSpire turnTo does nothing");

		spire.ch = nullptr;
		Dungeon::level = nullptr;
		(void)level;
	}

	// -------------------------------------- 6: CrystalWisp bob
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Probe<sprites::CrystalWispSprite::Red> wisp;
		checkFirstFrameId(wisp.idleAnim(), 26, "CrystalWisp Red offset 26");
		check(wisp.blood() == 0xFFFF7F00, "CrystalWisp Red blood");

		wisp.place(0);
		const float baseY = wisp.y;
		Game::timeTotal = 0.5f;
		wisp.update();
		const float bob =
		    std::fabs(static_cast<float>(std::sin(0.5)));
		checkNear(wisp.y, baseY + bob, "CrystalWisp bobs by |sin(time)|");
		checkNear(wisp.shadowOffsetValue(), 0.25f - 0.8f * bob,
		          "CrystalWisp shrinks its shadow while bobbing");

		Dungeon::level = nullptr;
		(void)level;
	}

	// -------------------------------------- 7: Ghoul crumple/die
	{
		Probe<sprites::GhoulSprite> ghoul;
		checkAnimation(ghoul.dieAnim(), 15, false, 5, "Ghoul die");
		const float frame3 = ghoul.dieAnim()->frames[3].left;

		ghoul.add(sprites::CharSprite::State::PARALYSED);
		check(ghoul.paused, "PARALYSED pauses the ghoul");
		ghoul.crumple();
		check(!ghoul.paused, "crumple() unpauses the ghoul");
		check(ghoul.currentAnim() != ghoul.idleAnim(),
		      "crumple() leaves the idle animation");

		ghoul.die();
		checkNear(ghoul.dieAnim()->frames[0].left, frame3,
		          "dying out of crumple reuses frame 3");
	}

	// -------------------------------------- 8: Mimic hiding
	{
		Probe<sprites::MimicSprite> mimic;
		checkAnimation(mimic.idleAnim(), 5, true, 5, "Mimic idle");
		checkNear(mimic.perspectiveRaiseValue(), 5.0f / 16.0f,
		          "Mimic raises the perspective by 5px");

		TestChar plain;
		mimic.hideMimic(plain);
		check(mimic.currentAnim() != mimic.idleAnim(),
		      "a non-mimic starts hiding");
		check(!mimic.visibleOutOfFFOV,
		      "normal hiding is not visible out of FOV");

		Mimic stealthy;
		stealthy.stealthy_ = true;
		mimic.hideMimic(stealthy);
		check(mimic.visibleOutOfFFOV,
		      "a stealthy mimic is visible out of FOV");

		mimic.visibleOutOfFFOV = true;
		mimic.play(mimic.idleAnim());
		check(!mimic.visibleOutOfFFOV,
		      "play(non-advanced-hiding) clears visibleOutOfFFOV");

		Probe<sprites::MimicSprite::Golden> golden;
		checkFirstFrameId(golden.idleAnim(), 3 + 16, "Golden Mimic offset 16");
	}

	// -------------------------------------- 9: HeroSprite
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<Hero> h = makeRef<Hero>();
		Dungeon::hero = h;
		g_heroForProvider = h.get();
		Dungeon::setHeroCharProvider(&heroCharProvider);
		{
			Probe<sprites::HeroSprite> hs;
			checkAnimation(hs.idleAnim(), 1, true, 8, "Hero idle");
			checkAnimation(hs.runAnim(), 20, true, 6, "Hero run");
			checkAnimation(hs.attackAnim(), 15, false, 4, "Hero attack");
			checkAnimation(hs.operateAnim(), 8, false, 4, "Hero operate");
			checkAnimation(hs.dieAnim(), 20, false, 6, "Hero die");
			check(hs.zapAnim() != hs.attackAnim(),
			      "Hero zap is a distinct clone");
			check(hs.zapAnim()->frames.size() ==
			          hs.attackAnim()->frames.size(),
			      "Hero zap copies the attack frames");
			check(hs.ch == h.get(), "HeroSprite links Dungeon.hero");
			check(h->sprite == static_cast<sprites::CharSprite*>(&hs),
			      "link() stores the sprite on the hero");

			hs.read();
			check(hs.currentAnim() != nullptr &&
			          hs.currentAnim()->frames.size() == 10,
			      "read() plays the ten-frame book animation");
			check(hs.animCallbackRef() != nullptr,
			      "read() installs the operate callback");

			hs.sprint(40.0f);
			checkNear(hs.runAnim()->delay, 1.0f / 40.0f / 20.0f,
			          "sprint() rescales the run delay");

			h->resting = true;
			hs.update();
		}

		// tiers()/avatar(): the tier film is exact in frame size, and the
		// avatar frame is the tier band.
		const TextureFilm tiers = sprites::HeroSprite::tiers();
		check(tiers.texWidth() == 12 * 128, "tiers() sheet width");
		check(tiers.get(0) != nullptr, "tier 0 exists");
		checkNear(tiers.get(0)->width(), 1.0f, "a tier band spans full width");
		checkNear(tiers.get(0)->height(), kCell, "a tier band is one frame high");

		Ref<Image> avatar =
		    sprites::HeroSprite::avatar(hero::HeroClass::WARRIOR, 1);
		check(avatar != nullptr, "avatar() returns an image");
		checkNear(avatar->frame().top, kCell, "avatar frame is tier 1's band");

		Dungeon::setHeroCharProvider(nullptr);
		g_heroForProvider = nullptr;
		Dungeon::hero = nullptr;
		Dungeon::level = nullptr;
		(void)level;
	}

	// -------------------------------------- 10: Goo pump state
	{
		Probe<sprites::GooSprite> goo;
		checkAnimation(goo.idleAnim(), 10, true, 5, "Goo idle");
		goo.pumpUp(2);
		check(goo.currentAnim() != nullptr &&
		          goo.currentAnim()->frames.size() == 5 &&
		          goo.currentAnim()->looped,
		      "pumpUp(2) plays the five-frame pump loop");
		goo.pumpAttack();
		check(goo.currentAnim() != nullptr &&
		          goo.currentAnim()->frames.size() == 6 &&
		          !goo.currentAnim()->looped,
		      "pumpAttack() plays the six-frame one-shot");
		check(goo.blood() == 0xFF000000, "Goo blood is black");
	}

	// -------------------------------------- 11: Mirror tier rebuild
	{
		Probe<sprites::MirrorSprite> mirror;
		checkAnimation(mirror.idleAnim(), 1, true, 8, "Mirror idle");
		mirror.updateArmor(3);
		checkAnimation(mirror.idleAnim(), 1, true, 8, "Mirror tier 3 idle");
		checkAnimation(mirror.runAnim(), 20, true, 6, "Mirror tier 3 run");
		check(mirror.currentAnim() == mirror.idleAnim(),
		      "updateArmor ends with idle()");
	}

	// -------------------------------------- 12: variant blood/offsets
	{
		Probe<sprites::ElementalSprite::Frost> frost;
		checkFirstFrameId(frost.idleAnim(), 28, "Elemental Frost offset 28");
		check(frost.blood() == 0xFF8EE3FF, "Elemental Frost blood");

		Probe<sprites::FistSprite::Rusted> rusted;
		checkFirstFrameId(rusted.idleAnim(), 30, "Fist Rusted offset 30");
		check(rusted.blood() == 0xFF7F7F7F, "Fist Rusted blood");

		Probe<sprites::CrystalGuardianSprite::Green> guardian;
		checkFirstFrameId(guardian.idleAnim(), 21, "CrystalGuardian Green offset");
		check(guardian.blood() == 0xFF85FFC8, "CrystalGuardian Green blood");
	}

	// -------------------------------------- 13: emitter-dependent hooks
	{
		Ref<TestLevel> level = installLevel(11, 11);

		// No emitter pool exists, so every branch is inert but safe.
		Probe<sprites::LotusSprite> lotus;
		checkNear(lotus.perspectiveRaiseValue(), 0.0f, "Lotus has no raise");
		TestMob mob;
		lotus.link(mob);
		lotus.update();
		lotus.die();

		Probe<sprites::EyeSprite> eye;
		eye.play(eye.idleAnim());
		check(eye.currentAnim() == eye.idleAnim(),
		      "Eye::play forwards to CharSprite::play");

		Probe<sprites::ImpSprite> imp;
		imp.play(imp.dieAnim());
		imp.onComplete(*imp.dieAnim());
		check(!imp.exists && !imp.alive, "Imp's death completion kills it");

		Dungeon::level = nullptr;
		(void)level;
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave34b_sprites_a: all %d checks passed\n", g_checks);
	return 0;
}
