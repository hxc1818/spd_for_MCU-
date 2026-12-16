// Tests for the SPD sprites second-half batch (wave 35R, B2): SkeletonSprite,
// SpawnerSprite, SpectralNecromancerSprite, SpinnerSprite, StatueSprite,
// SuccubusSprite, TormentedSpiritSprite, UndeadSprite, VaultBossElementalSprite,
// VaultMirrorSprite, VaultTokenDoorSprite, WandmakerSprite, WardSprite,
// WarlockSprite and YogSprite.
//
// WHAT THIS PINS
//  1. Each sprite's animation table keeps Java's exact fps (delay = 1/fps),
//     loop flag and frame-id sequence.
//  2. The frame geometry is Java's: every frame is a cell of the sprite's
//     TextureFilm (width * texWidth == Java frame width).
//  3. The constructor's play()/idle() entry point is the idle animation.
//  4. The sprites that override blood() keep Java's ARGB constant.
//  5. The structural overrides: cloned animations stay distinct objects with
//     the same delay/loop/frames, StatueSprite::setArmor rewrites the three
//     animation tables with the tier offset, SkeletonSprite::Vault is the
//     12x16 offset-21 variant, WardSprite::updateTier rebuilds the per-tier
//     single-frame set and shadow geometry, VaultBossElementalSprite switches
//     its whole table per form, WandmakerSprite has no attack animation, and
//     WardSprite never flips horizontally.
//
// The animation fields are protected on CharSprite (Java has them on the
// sprite), so a thin Probe subclass exposes them without changing the port.

#include <cmath>
#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SkeletonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpawnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpectralNecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpinnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/StatueSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SuccubusSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TormentedSpiritSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/UndeadSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultBossElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultMirrorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultTokenDoorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WandmakerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WarlockSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/YogSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SkeletonSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SpawnerSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SpectralNecromancerSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SpinnerSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::StatueSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SuccubusSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::TormentedSpiritSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::UndeadSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::VaultBossElementalSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::VaultMirrorSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::VaultTokenDoorSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::WandmakerSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::WardSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::WarlockSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::YogSprite;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::TextureFilm;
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

// Exposes the protected slots/geometry of a concrete sprite.
template <class S>
class Probe : public S {
public:
	Probe() : S() {}
	spd::Ref<MovieClip::Animation> idleAnim() { return this->idle_; }
	spd::Ref<MovieClip::Animation> runAnim() { return this->run_; }
	spd::Ref<MovieClip::Animation> attackAnim() { return this->attack_; }
	spd::Ref<MovieClip::Animation> operateAnim() { return this->operate_; }
	spd::Ref<MovieClip::Animation> zapAnim() { return this->zap_; }
	spd::Ref<MovieClip::Animation> dieAnim() { return this->die_; }
	spd::Ref<MovieClip::Animation> currentAnim() { return this->curAnim; }
	float perspectiveRaiseValue() { return this->perspectiveRaise; }
	float shadowWidthValue() { return this->shadowWidth; }
	float shadowHeightValue() { return this->shadowHeight; }
	bool renderShadowValue() { return this->renderShadow; }
};

// Java: new TextureFilm( texture, fw, fh ) with the headless placeholder sheet.
TextureFilm filmFor(int fw, int fh) {
	return spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	    sprites::headless::film(fw, fh);
}

void expectAnim(const spd::Ref<MovieClip::Animation>& anim, int fps,
                bool looped, const std::vector<int>& ids,
                const TextureFilm& film, int fw, int fh, const char* label) {
	check(anim != nullptr, label);
	if (anim == nullptr) {
		return;
	}
	check(anim->looped == looped, label);
	// Java: delay = 1f / fps; fps 0 gives +infinity (an always-visible frame).
	if (fps == 0) {
		check(std::isinf(anim->delay), label);
	} else {
		check(near(anim->delay, 1.0f / static_cast<float>(fps)), label);
	}
	check(anim->frames.size() == ids.size(), label);
	if (anim->frames.size() != ids.size()) {
		return;
	}
	std::size_t i = 0;
	bool all = true;
	for (int id : ids) {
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

// Java: x = y.clone() -- a distinct Animation with the same delay, loop flag
// and frames.
void checkClone(const spd::Ref<MovieClip::Animation>& clone,
                const spd::Ref<MovieClip::Animation>& source,
                const char* label) {
	check(clone != nullptr && source != nullptr, label);
	if (clone == nullptr || source == nullptr) {
		return;
	}
	check(clone != source, label);
	check(clone->looped == source->looped, label);
	check(near(clone->delay, source->delay), label);
	check(clone->frames.size() == source->frames.size(), label);
	if (clone->frames.size() != source->frames.size()) {
		return;
	}
	bool all = true;
	for (std::size_t i = 0; i < clone->frames.size(); ++i) {
		all = all && sameRect(clone->frames[i], source->frames[i]);
	}
	check(all, label);
}

// One sprite's whole standard animation table.
struct Expect {
	int fw;
	int fh;
	int idleFps;
	int runFps;
	int attackFps;
	int dieFps;
	std::vector<int> idle;
	std::vector<int> run;
	std::vector<int> attack;
	std::vector<int> die;
};

template <class S>
void checkSprite(const Expect& e, const char* name) {
	Probe<S> sprite;
	const TextureFilm film = filmFor(e.fw, e.fh);
	expectAnim(sprite.idleAnim(), e.idleFps, true, e.idle, film, e.fw, e.fh,
	           name);
	expectAnim(sprite.runAnim(), e.runFps, true, e.run, film, e.fw, e.fh,
	           name);
	expectAnim(sprite.attackAnim(), e.attackFps, false, e.attack, film, e.fw,
	           e.fh, name);
	expectAnim(sprite.dieAnim(), e.dieFps, false, e.die, film, e.fw, e.fh,
	           name);
	check(sprite.currentAnim() == sprite.idleAnim(), name);
}

// WardSprite's frames are arbitrary uvRects on a 64x16 headless film, so the
// test reconstructs that film's texel size and pins each tier's pixel size.
void expectWardTier(Probe<WardSprite>& s, int tier, int fw, int fh,
                    const char* label) {
	s.updateTier(tier);
	const TextureFilm film = filmFor(64, 16);
	const float texW = static_cast<float>(film.texWidth());
	const float texH = static_cast<float>(film.texHeight());

	const spd::Ref<MovieClip::Animation> idle = s.idleAnim();
	check(idle != nullptr, label);
	if (idle == nullptr || idle->frames.empty()) {
		return;
	}
	check(idle->frames.size() == 1, label);
	check(idle->looped, label);
	check(near(idle->delay, 1.0f), label);
	check(near(idle->frames[0].width() * texW, static_cast<float>(fw)), label);
	check(near(idle->frames[0].height() * texH, static_cast<float>(fh)),
	      label);

	checkClone(s.runAnim(), idle, label);
	checkClone(s.attackAnim(), idle, label);
	checkClone(s.dieAnim(), idle, label);
	check(s.currentAnim() == idle, label);

	if (tier <= 3) {
		check(near(s.perspectiveRaiseValue(),
		           (16.0f - static_cast<float>(fh)) / 32.0f),
		      label);
		check(near(s.shadowWidthValue(), 1.0f) &&
		          near(s.shadowHeightValue(), 1.0f),
		      label);
	} else {
		check(near(s.perspectiveRaiseValue(), 6 / 16.0f), label);
		check(near(s.shadowWidthValue(), 1.2f) &&
		          near(s.shadowHeightValue(), 0.25f),
		      label);
	}
}

}  // namespace

int main() {
	// SkeletonSprite.java: 12x15, idle 12, run 15, attack 15, die 12.
	checkSprite<SkeletonSprite>({12, 15, 12, 15, 15, 12,
	                             {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
	                              2, 3},
	                             {4, 5, 6, 7, 8, 9}, {14, 15, 16},
	                             {10, 11, 12, 13}},
	                            "SkeletonSprite");
	{
		Probe<SkeletonSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0xFFCCCCCCu,
		      "SkeletonSprite blood");
	}

	// SkeletonSprite.Vault.java: 12x16 (1px beard), frame offset 21.
	checkSprite<SkeletonSprite::Vault>(
	    {12, 16, 12, 15, 15, 12,
	     {21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 22, 23, 24},
	     {25, 26, 27, 28, 29, 30}, {35, 36, 37}, {31, 32, 33, 34}},
	    "SkeletonSprite::Vault");

	// SpawnerSprite.java: 16x16, idle 8 looped; run/attack/die are clones.
	{
		Probe<SpawnerSprite> s;
		const TextureFilm film = filmFor(16, 16);
		expectAnim(s.idleAnim(), 8, true,
		           {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, film,
		           16, 16, "SpawnerSprite idle");
		checkClone(s.runAnim(), s.idleAnim(), "SpawnerSprite run clone");
		checkClone(s.attackAnim(), s.idleAnim(),
		           "SpawnerSprite attack clone");
		checkClone(s.dieAnim(), s.idleAnim(), "SpawnerSprite die clone");
		check(s.currentAnim() == s.idleAnim(), "SpawnerSprite plays idle");
	}

	// SpectralNecromancerSprite.java: 16x16, film offset 16; attack is a zap
	// clone and charging is the zap tail.
	checkSprite<SpectralNecromancerSprite>(
	    {16, 16, 1, 8, 10, 10,
	     {16, 16, 16, 17, 16, 16, 16, 16, 17}, {16, 16, 16, 18, 19, 20},
	     {21, 22, 23, 24}, {25, 26, 27, 28}},
	    "SpectralNecromancerSprite");
	{
		Probe<SpectralNecromancerSprite> s;
		checkClone(s.attackAnim(), s.zapAnim(),
		           "SpectralNecromancerSprite attack is a zap clone");
		s.charge();
		const spd::Ref<MovieClip::Animation> charging = s.currentAnim();
		check(charging != nullptr && charging != s.zapAnim(), "charging");
		if (charging != nullptr && s.zapAnim() != nullptr &&
		    s.zapAnim()->frames.size() == 4 && charging->frames.size() == 2) {
			check(charging->looped, "charging looped");
			check(near(charging->delay, 1.0f / 5.0f), "charging fps 5");
			check(sameRect(charging->frames[0], s.zapAnim()->frames[2]) &&
			          sameRect(charging->frames[1], s.zapAnim()->frames[3]),
			      "charging is the zap tail");
		}
	}

	// SpinnerSprite.java: 16x16, idle 10, run 15, attack 12, die 12; zap is an
	// attack clone.
	checkSprite<SpinnerSprite>({16, 16, 10, 15, 12, 12,
	                            {0, 0, 0, 0, 0, 1, 0, 1}, {0, 2, 0, 3},
	                            {0, 4, 5, 0}, {6, 7, 8, 9}},
	                           "SpinnerSprite");
	{
		Probe<SpinnerSprite> s;
		checkClone(s.zapAnim(), s.attackAnim(), "SpinnerSprite zap clone");
		check(static_cast<unsigned>(s.blood()) == 0xFFBFE5B8u,
		      "SpinnerSprite blood");
	}

	// StatueSprite.java: 12x15, idle 2, run 15, attack 12, die 5; setArmor
	// shifts idle/run/attack by tierFrames[gate(0,tier,5)].
	checkSprite<StatueSprite>({12, 15, 2, 15, 12, 5,
	                           {0, 0, 0, 0, 0, 1, 1}, {2, 3, 4, 5, 6, 7},
	                           {8, 9, 10}, {11, 12, 13, 14, 15, 15}},
	                          "StatueSprite");
	{
		Probe<StatueSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0xFFCDCDB7u,
		      "StatueSprite blood");

		const TextureFilm film = filmFor(12, 15);
		s.setArmor(3);
		expectAnim(s.idleAnim(), 2, true, {43, 43, 43, 43, 43, 44, 44}, film,
		           12, 15, "StatueSprite setArmor(3) idle");
		expectAnim(s.runAnim(), 15, true, {45, 46, 47, 48, 49, 50}, film,
		           12, 15, "StatueSprite setArmor(3) run");
		expectAnim(s.attackAnim(), 12, false, {51, 52, 53}, film, 12, 15,
		           "StatueSprite setArmor(3) attack");
		expectAnim(s.dieAnim(), 5, false, {11, 12, 13, 14, 15, 15}, film, 12,
		           15, "StatueSprite setArmor(3) keeps armorless death");
		check(s.currentAnim() == s.idleAnim(), "StatueSprite setArmor plays idle");

		// GameMath.gate clamps to [0, 5].
		s.setArmor(9);
		expectAnim(s.idleAnim(), 2, true, {65, 65, 65, 65, 65, 66, 66}, film,
		           12, 15, "StatueSprite setArmor(9) clamps to 5");
		s.setArmor(-1);
		expectAnim(s.idleAnim(), 2, true, {0, 0, 0, 0, 0, 1, 1}, film, 12, 15,
		           "StatueSprite setArmor(-1) clamps to 0");
	}

	// SuccubusSprite.java: 12x15, idle 8, run 15, attack 12, die 10 {12}.
	checkSprite<SuccubusSprite>({12, 15, 8, 15, 12, 10,
	                             {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                              1, 2, 2, 2, 2, 1},
	                             {3, 4, 5, 6, 7, 8}, {9, 10, 11}, {12}},
	                            "SuccubusSprite");

	// TormentedSpiritSprite.java: 14x15, frame offset 9.
	checkSprite<TormentedSpiritSprite>({14, 15, 5, 10, 10, 8,
	                                    {9, 10}, {9, 10}, {9, 11, 12},
	                                    {9, 13, 14, 15, 16}},
	                                   "TormentedSpiritSprite");
	{
		Probe<TormentedSpiritSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0x88BB0000u,
		      "TormentedSpiritSprite blood");
	}

	// UndeadSprite.java: 12x16, idle 12, run 15, attack 15, die 12.
	checkSprite<UndeadSprite>({12, 16, 12, 15, 15, 12,
	                           {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2,
	                            3},
	                           {4, 5, 6, 7, 8, 9}, {14, 15, 16},
	                           {10, 11, 12, 13}},
	                          "UndeadSprite");
	{
		Probe<UndeadSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0xFFCCCCCCu,
		      "UndeadSprite blood");
	}

	// VaultBossElementalSprite.java: 31x30, 16-frame form blocks; the form
	// enum is FIRE, FROST, SHOCK (0/1/2). Zap and operate are attack clones.
	{
		Probe<VaultBossElementalSprite> s;
		const TextureFilm film = filmFor(31, 30);
		using Form = VaultBossElementalSprite::ElementalForm;

		s.setForm(Form::FIRE);
		expectAnim(s.idleAnim(), 10, true, {0, 1, 2, 3}, film, 31, 30,
		           "VaultBossElemental FIRE idle");
		expectAnim(s.runAnim(), 12, true, {0, 1, 2, 3}, film, 31, 30,
		           "VaultBossElemental FIRE run");
		expectAnim(s.attackAnim(), 12, false, {4, 5, 6}, film, 31, 30,
		           "VaultBossElemental FIRE attack");
		checkClone(s.zapAnim(), s.attackAnim(),
		           "VaultBossElemental FIRE zap clone");
		expectAnim(s.dieAnim(), 15, false, {7, 8, 9, 10, 11, 12, 13, 12},
		           film, 31, 30, "VaultBossElemental FIRE die");
		checkClone(s.operateAnim(), s.attackAnim(),
		           "VaultBossElemental FIRE operate clone");
		check(s.currentAnim() == s.idleAnim(),
		      "VaultBossElemental FIRE plays idle");
		check(static_cast<unsigned>(s.blood()) == 0xFFFFBB33u,
		      "VaultBossElemental FIRE blood");

		s.setForm(Form::FROST);
		expectAnim(s.idleAnim(), 10, true, {16, 17, 18, 19}, film, 31, 30,
		           "VaultBossElemental FROST idle");
		expectAnim(s.attackAnim(), 12, false, {20, 21, 22}, film, 31, 30,
		           "VaultBossElemental FROST attack");
		expectAnim(s.dieAnim(), 15, false, {23, 24, 25, 26, 27, 28, 29, 28},
		           film, 31, 30, "VaultBossElemental FROST die");
		check(static_cast<unsigned>(s.blood()) == 0xFF8EE3FFu,
		      "VaultBossElemental FROST blood");

		s.setForm(Form::SHOCK);
		expectAnim(s.idleAnim(), 10, true, {32, 33, 34, 35}, film, 31, 30,
		           "VaultBossElemental SHOCK idle");
		expectAnim(s.attackAnim(), 12, false, {36, 37, 38}, film, 31, 30,
		           "VaultBossElemental SHOCK attack");
		expectAnim(s.dieAnim(), 15, false, {39, 40, 41, 42, 43, 44, 45, 44},
		           film, 31, 30, "VaultBossElemental SHOCK die");
		check(static_cast<unsigned>(s.blood()) == 0xFFFFFF85u,
		      "VaultBossElemental SHOCK blood");
	}

	// VaultMirrorSprite.java: 16x23, idle 15 looped (48 stills, then a 9-frame
	// shine); every other animation is a clone.
	{
		Probe<VaultMirrorSprite> s;
		const TextureFilm film = filmFor(16, 23);
		std::vector<int> ids(48, 0);
		for (int i = 1; i <= 9; ++i) {
			ids.push_back(i);
		}
		expectAnim(s.idleAnim(), 15, true, ids, film, 16, 23,
		           "VaultMirrorSprite idle");
		checkClone(s.runAnim(), s.idleAnim(), "VaultMirrorSprite run clone");
		checkClone(s.attackAnim(), s.idleAnim(),
		           "VaultMirrorSprite attack clone");
		checkClone(s.dieAnim(), s.idleAnim(), "VaultMirrorSprite die clone");
		check(s.currentAnim() == s.idleAnim(), "VaultMirrorSprite plays idle");
		check(!s.renderShadowValue(), "VaultMirrorSprite shadowless");
		check(s.visibleOutOfFFOV, "VaultMirrorSprite visible out of FOV");
		s.flipHorizontal = true;
		s.turnTo(0, 1);
		check(!s.flipHorizontal, "VaultMirrorSprite never flips");
	}

	// VaultTokenDoorSprite.java: 16x16, idle 1 non-looped {0}; clones.
	{
		Probe<VaultTokenDoorSprite> s;
		const TextureFilm film = filmFor(16, 16);
		expectAnim(s.idleAnim(), 1, false, {0}, film, 16, 16,
		           "VaultTokenDoorSprite idle");
		checkClone(s.runAnim(), s.idleAnim(),
		           "VaultTokenDoorSprite run clone");
		checkClone(s.attackAnim(), s.idleAnim(),
		           "VaultTokenDoorSprite attack clone");
		checkClone(s.dieAnim(), s.idleAnim(),
		           "VaultTokenDoorSprite die clone");
		check(s.currentAnim() == s.idleAnim(),
		      "VaultTokenDoorSprite plays idle");
		check(!s.renderShadowValue(), "VaultTokenDoorSprite shadowless");
		check(s.visibleOutOfFFOV, "VaultTokenDoorSprite visible out of FOV");
	}

	// WandmakerSprite.java: 12x14, idle 10 looped, run 20 {0}, die 20 {0};
	// there is no attack animation.
	{
		Probe<WandmakerSprite> s;
		const TextureFilm film = filmFor(12, 14);
		expectAnim(s.idleAnim(), 10, true,
		           {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3,
		            3, 3, 3, 2, 1},
		           film, 12, 14, "WandmakerSprite idle");
		expectAnim(s.runAnim(), 20, true, {0}, film, 12, 14,
		           "WandmakerSprite run");
		expectAnim(s.dieAnim(), 20, false, {0}, film, 12, 14,
		           "WandmakerSprite die");
		check(s.attackAnim() == nullptr,
		      "WandmakerSprite has no attack animation");
		check(s.currentAnim() == s.idleAnim(), "WandmakerSprite plays idle");
	}

	// WardSprite.java: six per-tier single-frame idles (uvRect sizes), cloned
	// into run/attack/die, with tier-dependent shadow geometry.
	{
		Probe<WardSprite> s;
		expectWardTier(s, 1, 9, 10, "WardSprite tier 1");
		expectWardTier(s, 2, 11, 12, "WardSprite tier 2");
		expectWardTier(s, 3, 15, 16, "WardSprite tier 3");
		expectWardTier(s, 4, 6, 13, "WardSprite tier 4");
		expectWardTier(s, 5, 6, 15, "WardSprite tier 5");
		expectWardTier(s, 6, 8, 15, "WardSprite tier 6");
		check(static_cast<unsigned>(s.blood()) == 0xFFCC33FFu,
		      "WardSprite blood");
		s.flipHorizontal = true;
		// WardSprite.turnTo is a no-op (WardSprite.java:79-82): a call that
		// would flip the base CharSprite (0 -> 1 sets flip false) must leave
		// the flag untouched.
		s.turnTo(0, 1);
		check(s.flipHorizontal, "WardSprite never flips");
		s.flipHorizontal = false;
		s.turnTo(1, 0);
		check(!s.flipHorizontal, "WardSprite never flips (reverse)");
	}

	// WarlockSprite.java: 12x15, idle 2, run 15, attack 12, die 15; zap is an
	// attack clone.
	checkSprite<WarlockSprite>({12, 15, 2, 15, 12, 15,
	                            {0, 0, 0, 1, 0, 0, 1, 1}, {0, 2, 3, 4},
	                            {0, 5, 6}, {0, 7, 8, 8, 9, 10}},
	                           "WarlockSprite");
	{
		Probe<WarlockSprite> s;
		checkClone(s.zapAnim(), s.attackAnim(), "WarlockSprite zap clone");
	}

	// YogSprite.java: 20x19, idle 10, run 12 {0}, attack 12 {0}, die 10.
	checkSprite<YogSprite>({20, 19, 10, 12, 12, 10,
	                        {0, 1, 2, 2, 1, 0, 3, 4, 4, 3, 0, 5, 6, 6, 5},
	                        {0}, {0}, {0, 7, 8, 9}},
	                       "YogSprite");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35_sprites_b2: all %d checks passed\n", g_checks);
	return 0;
}
