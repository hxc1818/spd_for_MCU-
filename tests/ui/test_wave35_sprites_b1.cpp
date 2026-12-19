// Tests for the SPD sprites B1 batch (wave 35R): AcidicSprite, MissileSprite,
// MonkSprite, NecromancerSprite, NewbornElementalSprite, PhantomPiranhaSprite,
// PiranhaSprite, PrismaticSprite, PylonSprite, RatKingSprite, RipperSprite,
// RotHeartSprite, ScorpioSprite, SeniorSprite, SentrySprite, ShamanSprite,
// ShopkeeperSprite and TenguSprite.
//
// WHAT THIS PINS
//  1. Each sprite's idle/run/attack/die animation keeps Java's exact fps
//     (delay = 1/fps), loop flag and frame-id sequence.
//  2. The frame geometry is Java's: every frame is a cell of the sprite's
//     TextureFilm (width * texWidth == Java frame width).
//  3. The constructor's play()/idle() entry point is the animation Java plays.
//  4. The sprites that override blood() keep Java's ARGB constant.
//  5. The per-variant frame offsets (Shaman, Sentry), Pylon's activate() idle
//     swap, Tengu's isMoving handshake and Prismatic's time-based tint.
//  6. The two nested missile items (ScorpioShot, TenguShuriken): their sheet
//     image, JVM class name, isInstanceOf chain and MissileSprite angular
//     speed; MissileSprite's own speed/angle/flip setup.
//
// The animation fields are protected on CharSprite (Java has them on the
// sprite), so a thin Probe subclass exposes them without changing the port.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AcidicSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MonkSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NewbornElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PhantomPiranhaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PiranhaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PrismaticSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PylonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatKingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RipperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RotHeartSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ScorpioSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SeniorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShamanSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShopkeeperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    AcidicSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    HeroSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    MissileSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    MonkSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    NecromancerSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    NewbornElementalSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    PhantomPiranhaSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    PiranhaSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    PrismaticSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    PylonSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    RatKingSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    RipperSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    RotHeartSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    ScorpioSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    SeniorSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    SentrySprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    ShamanSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    ShopkeeperSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    TenguSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Item;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
    ItemSpriteSheet;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::RectF;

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

bool near(float a, float b) {
	const float d = a - b;
	return (d < 0.0f ? -d : d) <= 1e-4f;
}

bool sameRect(const RectF& a, const RectF& b) {
	return near(a.left, b.left) && near(a.top, b.top) &&
	       near(a.right, b.right) && near(a.bottom, b.bottom);
}

// Exposes the protected animation slots of a concrete sprite.
template <class S>
class Probe : public S {
public:
	Probe() : S() {}
	spd::Ref<MovieClip::Animation> idleAnim() { return this->idle_; }
	spd::Ref<MovieClip::Animation> runAnim() { return this->run_; }
	spd::Ref<MovieClip::Animation> attackAnim() { return this->attack_; }
	spd::Ref<MovieClip::Animation> zapAnim() { return this->zap_; }
	spd::Ref<MovieClip::Animation> dieAnim() { return this->die_; }
	spd::Ref<MovieClip::Animation> currentAnim() { return this->curAnim; }
	void playAnim(const spd::Ref<MovieClip::Animation>& anim) {
		this->play(anim);
	}
};

// Java: new TextureFilm( texture, fw, fh ) with the headless placeholder sheet.
TextureFilm filmFor(int fw, int fh) {
	return spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	    sprites::headless::film(fw, fh);
}

struct AnimExpect {
	int fps;
	bool looped;
	std::initializer_list<int> ids;
};

void expectAnim(const spd::Ref<MovieClip::Animation>& anim,
                const AnimExpect& expect, const TextureFilm& film, int fw,
                int fh, const char* label) {
	check(anim != nullptr, label);
	if (anim == nullptr) {
		return;
	}
	check(anim->looped == expect.looped, label);
	// Java: delay = 1f / fps; fps 0 gives +infinity (an always-visible frame).
	if (expect.fps == 0) {
		check(std::isinf(anim->delay), label);
	} else {
		check(near(anim->delay, 1.0f / static_cast<float>(expect.fps)), label);
	}
	check(anim->frames.size() == expect.ids.size(), label);
	if (anim->frames.size() != expect.ids.size()) {
		return;
	}
	std::size_t i = 0;
	bool all = true;
	for (int id : expect.ids) {
		const RectF* want = film.get(id);
		all = all && want != nullptr && sameRect(anim->frames[i], *want);
		++i;
	}
	check(all, label);
	// Geometry: the normalised cell times the film width is Java's pixel size.
	check(near(anim->frames[0].width() * static_cast<float>(film.texWidth()),
	           static_cast<float>(fw)),
	      label);
	check(near(anim->frames[0].height() * static_cast<float>(film.texHeight()),
	           static_cast<float>(fh)),
	      label);
}

// Java: zap = attack.clone() -- a distinct object with identical contents.
void checkClone(const spd::Ref<MovieClip::Animation>& clone,
                const spd::Ref<MovieClip::Animation>& source,
                const char* label) {
	check(clone != nullptr && source != nullptr && clone != source, label);
	if (clone == nullptr || source == nullptr) {
		return;
	}
	check(clone->looped == source->looped, label);
	check(near(clone->delay, source->delay), label);
	check(clone->frames.size() == source->frames.size(), label);
	bool all = clone->frames.size() == source->frames.size();
	for (std::size_t i = 0; all && i < clone->frames.size(); ++i) {
		all = sameRect(clone->frames[i], source->frames[i]);
	}
	check(all, label);
}

// One sprite's whole animation table.
struct Expect {
	int fw;
	int fh;
	AnimExpect idle;
	AnimExpect run;
	AnimExpect attack;
	AnimExpect die;
};

template <class S>
void checkSprite(const Expect& e, const char* name, bool currentIsIdle = true) {
	Probe<S> sprite;
	const TextureFilm film = filmFor(e.fw, e.fh);
	expectAnim(sprite.idleAnim(), e.idle, film, e.fw, e.fh, name);
	expectAnim(sprite.runAnim(), e.run, film, e.fw, e.fh, name);
	expectAnim(sprite.attackAnim(), e.attack, film, e.fw, e.fh, name);
	expectAnim(sprite.dieAnim(), e.die, film, e.fw, e.fh, name);
	if (currentIsIdle) {
		check(sprite.currentAnim() == sprite.idleAnim(), name);
	}
}

void checkBlood(int got, unsigned want, const char* label) {
	check(static_cast<unsigned>(got) == want, label);
}

// First frame of `anim` is film cell `id`.
void checkFirstFrame(const spd::Ref<MovieClip::Animation>& anim,
                     const TextureFilm& film, int id, const char* label) {
	check(anim != nullptr && !anim->frames.empty(), label);
	if (anim == nullptr || anim->frames.empty()) {
		return;
	}
	const RectF* want = film.get(id);
	check(want != nullptr && sameRect(anim->frames[0], *want), label);
}

}  // namespace

int main() {
	// ------------------------------------------------------------- 1: Acidic
	checkSprite<AcidicSprite>(
	    {17,
	     17,
	     {12, true,
	      {15, 15, 15, 15, 15, 15, 15, 15, 16, 17, 16, 17, 16, 17}},
	     {4, true, {20, 21}},
	     {15, false, {15, 18, 19}},
	     {12, false, {15, 22, 23, 24, 25}}},
	    "AcidicSprite");
	{
		Probe<AcidicSprite> s;
		checkBlood(s.blood(), 0xFF66FF22u, "AcidicSprite blood");
		checkClone(s.zapAnim(), s.attackAnim(), "AcidicSprite zap clone");
	}

	// -------------------------------------------------------------- 2: Monk
	checkSprite<MonkSprite>({15,
	                         14,
	                         {6, true, {1, 0, 1, 2}},
	                         {15, true, {11, 12, 13, 14, 15, 16}},
	                         {12, false, {3, 4, 3, 4}},
	                         {15, false, {1, 7, 8, 8, 9, 10}}},
	                        "MonkSprite");

	// -------------------------------------------------------- 3: Necromancer
	checkSprite<NecromancerSprite>(
	    {16,
	     16,
	     {1, true, {0, 0, 0, 1, 0, 0, 0, 0, 1}},
	     {8, true, {0, 0, 0, 2, 3, 4}},
	     {10, false, {5, 6, 7, 8}},
	     {10, false, {9, 10, 11, 12}}},
	    "NecromancerSprite");
	{
		Probe<NecromancerSprite> s;
		// Java: attack = zap.clone().
		checkClone(s.attackAnim(), s.zapAnim(), "Necromancer attack is zap clone");
	}

	// -------------------------------------------------- 4: NewbornElemental
	checkSprite<NewbornElementalSprite>(
	    {12,
	     14,
	     {10, true, {21, 22, 23}},
	     {12, true, {21, 22, 24}},
	     {15, false, {25, 26, 27}},
	     {15, false, {28, 29, 30, 31, 32, 33, 34, 33}}},
	    "NewbornElementalSprite");
	{
		Probe<NewbornElementalSprite> s;
		checkBlood(s.blood(), 0xFFFF7D13u, "NewbornElementalSprite blood");
	}

	// ---------------------------------------------------- 5: PhantomPiranha
	checkSprite<PhantomPiranhaSprite>(
	    {12,
	     16,
	     {8, true, {21, 22, 23, 22}},
	     {20, true, {21, 22, 23, 22}},
	     {20, false, {24, 25, 26, 27, 28, 29, 30, 31, 32}},
	     {4, false, {33, 34, 35}}},
	    "PhantomPiranhaSprite");

	// ------------------------------------------------------------ 6: Piranha
	checkSprite<PiranhaSprite>({12,
	                            16,
	                            {8, true, {0, 1, 2, 1}},
	                            {20, true, {0, 1, 2, 1}},
	                            {20, false, {3, 4, 5, 6, 7, 8, 9, 10, 11}},
	                            {4, false, {12, 13, 14}}},
	                           "PiranhaSprite");

	// ----------------------------------------------------------- 7: Prismatic
	// MirrorSprite (its base) rebuilds the table from HeroSprite.tiers().
	{
		Probe<PrismaticSprite> s;
		const TextureFilm film(HeroSprite::tiers(), 0, 12, 15);
		expectAnim(s.idleAnim(), {1, true, {0, 0, 0, 1, 0, 0, 1, 1}}, film, 12,
		           15, "PrismaticSprite idle");
		expectAnim(s.runAnim(), {20, true, {2, 3, 4, 5, 6, 7}}, film, 12, 15,
		           "PrismaticSprite run");
		expectAnim(s.attackAnim(), {15, false, {13, 14, 15, 0}}, film, 12, 15,
		           "PrismaticSprite attack");
		expectAnim(s.dieAnim(), {20, false, {0}}, film, 12, 15,
		           "PrismaticSprite die");
		check(s.currentAnim() == s.idleAnim(), "PrismaticSprite plays idle");

		// Java: interval = (Game.timeTotal % 9) / 3f; tint(r, g, b, 0.5f).
		// t = 0 -> interval 0 -> (1, 0, -1)
		Game::timeTotal = 0;
		s.update();
		check(near(s.ra, 0.5f) && near(s.ga, 0.0f) && near(s.ba, -0.5f) &&
		          near(s.rm, 0.5f),
		      "PrismaticSprite tint at t=0");
		// t = 3 -> interval 1 -> (0, 1, 0)
		Game::timeTotal = 3;
		s.update();
		check(near(s.ra, 0.0f) && near(s.ga, 0.5f) && near(s.ba, 0.0f),
		      "PrismaticSprite tint at t=3");
		// t = 6 -> interval 2 -> (0, 0, 1)
		Game::timeTotal = 6;
		s.update();
		check(near(s.ra, 0.0f) && near(s.ga, 0.0f) && near(s.ba, 0.5f),
		      "PrismaticSprite tint at t=6");
		Game::timeTotal = 0;
	}

	// -------------------------------------------------------------- 8: Pylon
	checkSprite<PylonSprite>({10,
	                          20,
	                          {1, false, {0}},
	                          {1, false, {0}},
	                          {1, false, {0}},
	                          {1, false, {2}}},
	                         "PylonSprite");
	{
		Probe<PylonSprite> s;
		checkBlood(s.blood(), 0xFFFFFF88u, "PylonSprite blood");
		const TextureFilm film = filmFor(10, 20);
		s.activate();  // idle = activeIdle.clone(); idle();
		checkFirstFrame(s.currentAnim(), film, 1, "PylonSprite activate frame 1");
		check(s.currentAnim() == s.idleAnim(),
		      "PylonSprite activate swaps idle");
	}

	// ------------------------------------------------------------ 9: RatKing
	// Java's resetAnims() picks the film height and frame offset from the
	// current holiday (APRIL_FOOLS -> 16/17, WINTER_HOLIDAYS -> 24/17, else
	// 0/16), so the expectation is derived from the same holiday clock the
	// sprite reads instead of pinning one season.
	int ratKingC = 0;
	int ratKingHeight = 16;
	switch (spd::game::com::shatteredpixel::shatteredpixeldungeon::utils::
	            Holiday::getCurrentHoliday()) {
	case spd::game::com::shatteredpixel::shatteredpixeldungeon::utils::
	    Holiday::Type::APRIL_FOOLS:
		ratKingC = 16;
		ratKingHeight = 17;
		break;
	case spd::game::com::shatteredpixel::shatteredpixeldungeon::utils::
	    Holiday::Type::WINTER_HOLIDAYS:
		ratKingC = 24;
		ratKingHeight = 17;
		break;
	default:
		break;
	}
	checkSprite<RatKingSprite>(
	    {16,
	     ratKingHeight,
	     {2, true, {ratKingC + 0, ratKingC + 0, ratKingC + 0, ratKingC + 1}},
	     {10,
	      true,
	      {ratKingC + 2, ratKingC + 3, ratKingC + 4, ratKingC + 5,
	       ratKingC + 6}},
	     {15, false, {ratKingC + 0}},
	     {10, false, {ratKingC + 0}}},
	    "RatKingSprite");
	{
		Probe<RatKingSprite> s;
		check(!s.festive, "RatKingSprite festive defaults to false");
	}

	// ------------------------------------------------------------- 10: Ripper
	checkSprite<RipperSprite>({15,
	                           14,
	                           {4, true, {1, 0, 1, 2}},
	                           {15, true, {3, 4, 5, 6, 7, 8}},
	                           {12, false, {0, 9, 10, 9}},
	                           {15, false, {1, 13, 14, 15, 16}}},
	                          "RipperSprite");

	// ----------------------------------------------------------- 11: RotHeart
	checkSprite<RotHeartSprite>({16,
	                             16,
	                             {1, true, {0}},
	                             {1, true, {0}},
	                             {1, false, {0}},
	                             {8, false, {1, 2, 3, 4, 5, 6, 7, 7, 7}}},
	                            "RotHeartSprite");
	{
		Probe<RotHeartSprite> s;
		checkBlood(s.blood(), 0xFF88CC44u, "RotHeartSprite blood");
		// Java: turnTo does nothing.
		s.flipHorizontal = true;
		s.turnTo(0, 100);
		check(s.flipHorizontal, "RotHeartSprite turnTo is a no-op");
	}

	// ----------------------------------------------------------- 12: Scorpio
	checkSprite<ScorpioSprite>(
	    {17,
	     17,
	     {12, true, {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 1, 2, 1, 2}},
	     {8, true, {5, 5, 6, 6}},
	     {15, false, {0, 3, 4}},
	     {12, false, {0, 7, 8, 9, 10}}},
	    "ScorpioSprite");
	{
		Probe<ScorpioSprite> s;
		checkBlood(s.blood(), 0xFF44FF22u, "ScorpioSprite blood");
		checkClone(s.zapAnim(), s.attackAnim(), "ScorpioSprite zap clone");
	}

	// ---------------------------------------------------------- 13: Senior
	checkSprite<SeniorSprite>({15,
	                           14,
	                           {6, true, {18, 17, 18, 19}},
	                           {15, true, {28, 29, 30, 31, 32, 33}},
	                           {12, false, {20, 21, 20, 21}},
	                           {15, false, {18, 24, 25, 25, 26, 27}}},
	                          "SeniorSprite");

	// ----------------------------------------------------------- 14: Sentry
	checkSprite<SentrySprite::Red>({8,
	                                15,
	                                {1, true, {0}},
	                                {1, true, {0}},
	                                {1, true, {0}},
	                                {1, true, {0}}},
	                               "SentrySprite::Red");
	{
		Probe<SentrySprite::VaultScan> scan;
		const TextureFilm film = filmFor(8, 15);
		checkFirstFrame(scan.idleAnim(), film, 1,
		                "SentrySprite::VaultScan frame 1");
		checkClone(scan.zapAnim(), scan.idleAnim(), "Sentry VaultScan zap clone");
	}
	{
		Probe<SentrySprite::VaultLaser> laser;
		const TextureFilm film = filmFor(8, 15);
		checkFirstFrame(laser.idleAnim(), film, 2,
		                "SentrySprite::VaultLaser frame 2");
	}

	// ----------------------------------------------------------- 15: Shaman
	checkSprite<ShamanSprite::Red>({12,
	                                15,
	                                {2, true, {0, 0, 0, 1, 0, 0, 1, 1}},
	                                {12, true, {4, 5, 6, 7}},
	                                {12, false, {2, 3, 0}},
	                                {12, false, {8, 9, 10}}},
	                               "ShamanSprite::Red");
	{
		const TextureFilm film = filmFor(12, 15);
		Probe<ShamanSprite::Blue> blue;
		checkFirstFrame(blue.idleAnim(), film, 21, "ShamanSprite::Blue offset");
		checkClone(blue.zapAnim(), blue.attackAnim(), "Shaman Blue zap clone");
		Probe<ShamanSprite::Purple> purple;
		checkFirstFrame(purple.idleAnim(), film, 42,
		                "ShamanSprite::Purple offset");
		Probe<ShamanSprite::Vault> vault;
		checkFirstFrame(vault.idleAnim(), film, 63,
		                "ShamanSprite::Vault offset");
	}

	// ------------------------------------------------------- 16: Shopkeeper
	{
		Probe<ShopkeeperSprite> s;
		const TextureFilm film = filmFor(14, 14);
		expectAnim(s.idleAnim(), {10, true, {1, 1, 1, 1, 1, 0, 0, 0, 0}}, film,
		           14, 14, "ShopkeeperSprite idle");
		checkClone(s.runAnim(), s.idleAnim(), "Shopkeeper run is idle clone");
		checkClone(s.attackAnim(), s.idleAnim(),
		           "Shopkeeper attack is idle clone");
		expectAnim(s.dieAnim(), {20, false, {0}}, film, 14, 14,
		           "ShopkeeperSprite die");
		check(s.currentAnim() == s.idleAnim(), "ShopkeeperSprite plays idle");
	}

	// ------------------------------------------------------------- 17: Tengu
	checkSprite<TenguSprite>({14,
	                          16,
	                          {2, true, {0, 0, 0, 1}},
	                          {15, false, {2, 3, 4, 5, 0}},
	                          {15, false, {6, 7, 7, 0}},
	                          {8, false, {8, 9, 10, 10, 10, 10, 10, 10}}},
	                         "TenguSprite", false);
	{
		Probe<TenguSprite> s;
		checkClone(s.zapAnim(), s.attackAnim(), "TenguSprite zap clone");
		// Java: the constructor does play(run); isMoving = true.
		check(s.currentAnim() == s.runAnim(), "TenguSprite starts on run");
		check(s.isMoving, "TenguSprite starts moving");
		// Java: play(anim) clears isMoving for anything but run.
		s.playAnim(s.idleAnim());
		check(!s.isMoving, "TenguSprite play(idle) clears isMoving");
		// move() needs Dungeon.level (place/turnTo), so the handshake is
		// exercised through the same state move() sets.
		s.isMoving = true;
		// Java: onComplete(run) -> isMoving = false; idle();
		s.onComplete(*s.runAnim());
		check(!s.isMoving && s.currentAnim() == s.idleAnim(),
		      "TenguSprite onComplete(run) goes idle");
	}

	// ------------------------------------------------- 18: MissileSprite
	{
		// The nested missile items.
		const spd::Ref<ScorpioSprite::ScorpioShot> shot =
		    spd::makeRef<ScorpioSprite::ScorpioShot>();
		check(shot->image() == ItemSpriteSheet::FISHING_SPEAR,
		      "ScorpioShot image is FISHING_SPEAR");
		check(std::strcmp(shot->javaClassName(),
		                  ScorpioSprite::ScorpioShot::className()) == 0,
		      "ScorpioShot javaClassName");
		check(shot->isInstanceOf(ScorpioSprite::ScorpioShot::className()),
		      "ScorpioShot isInstanceOf itself");
		check(shot->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.Item"),
		      "ScorpioShot isInstanceOf Item");

		const spd::Ref<TenguSprite::TenguShuriken> shuriken =
		    spd::makeRef<TenguSprite::TenguShuriken>();
		check(shuriken->image() == ItemSpriteSheet::SHURIKEN,
		      "TenguShuriken image is SHURIKEN");
		check(std::strcmp(shuriken->javaClassName(),
		                  TenguSprite::TenguShuriken::className()) == 0,
		      "TenguShuriken javaClassName");
		check(shuriken->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.Item"),
		      "TenguShuriken isInstanceOf Item");
		check(!shot->isInstanceOf(TenguSprite::TenguShuriken::className()),
		      "ScorpioShot is not a TenguShuriken");

		// Java: ANGULAR_SPEEDS -- 0 for ScorpioShot, 2160 for TenguShuriken,
		// 720 default for everything else.
		check(MissileSprite::angularSpeedFor(shot.get()) == 0,
		      "ScorpioShot angular speed 0");
		check(MissileSprite::angularSpeedFor(shuriken.get()) == 2160,
		      "TenguShuriken angular speed 2160");
		const spd::Ref<Item> plain = spd::makeRef<Item>();
		check(MissileSprite::angularSpeedFor(plain.get()) == 720,
		      "plain Item angular speed 720");
		// A null item is Java's NPE at item.getClass(), refused loudly by
		// angularSpeedFor; it has no return value to pin.
	}
	{
		// setup(): straight and leftward throws.
		Group group;
		MissileSprite missile;
		missile.parent = &group;
		const spd::Ref<Item> plain = spd::makeRef<Item>();

		missile.reset(PointF(0, 0), PointF(100, 0), plain.get(), nullptr);
		check(near(missile.speed.x, 240) && near(missile.speed.y, 0),
		      "Missile straight speed is SPEED along +x");
		check(near(missile.angle, 45), "Missile straight angle 45");
		check(!missile.flipHorizontal, "Missile straight does not flip");
		check(missile.angularSpeed == 720, "Missile straight default spin");
		check(group.length == 1, "Missile adds one PosTweener");

		missile.reset(PointF(100, 0), PointF(0, 0), plain.get(), nullptr);
		check(near(missile.speed.x, -240) && near(missile.speed.y, 0),
		      "Missile left speed is SPEED along -x");
		check(near(missile.angle, 315), "Missile left angle is 225 + 90");
		check(missile.flipHorizontal, "Missile left flips");
		check(missile.angularSpeed == -720, "Missile left spin is negated");
		check(group.length == 2, "Missile adds a second PosTweener");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35_sprites_b1: all %d checks passed\n", g_checks);
	return 0;
}
