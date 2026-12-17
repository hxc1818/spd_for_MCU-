// Wave 40 lane D tests: rendering completeness.
//
// WHAT THIS PINS
//  1. GuardianSprite: the STATUE sheet and 12x15 frame geometry inherited
//     from StatueSprite, its idle table, and the blue 0.2 tint that both the
//     constructor and resetColor() apply.
//  2. NecroSkeletonSprite: the SKELETON sheet, 12x15 geometry, the skeleton
//     idle table, and brightness(0.75) re-applied by resetColor().
//  3. AfterImageSprite: MirrorSprite's hero sheet and 12x15 geometry,
//     updateArmor() forcing armor tier 6 (the heroic band of tiers()),
//     resetColor()'s 0.6 alpha, and die()'s 3-second fade that erases the
//     sprite without interrupting the current animation.
//  4. Window drop shadow: the real effects::ShadowBox over
//     interfaces/shadow.png, with SIZE (16) inset around the chrome,
//     boxRect() sizing in patch units, am 0.5, and the shadow following
//     offset().
//  5. Emitter blend/revive: lightMode tracks Factory::lightMode() on every
//     start, revive() keeps the last blend mode but restores the re-arm
//     defaults, and a revived emitter still emits.
//  6. GradientTexture: Java's N x 1 orientation at the baked resolution, the
//     exact first/last stops, per-channel straight-alpha interpolation, the
//     single-colour case, and the Archs/TitleBackground darkness quads keeping
//     Java's exact geometry with the baked resolution as the scale divisor.
//  7. Mob sprite registry: GuardianTrap$Guardian and NecroSkeleton resolve
//     their spriteClass through Mob::sprite() to the new C++ sprites (kept as
//     one session instance per mob), while Mob::newSprite() creates a fresh
//     instance and returns null for an unregistered class.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GuardianTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AfterImageSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecroSkeletonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Archs.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GradientTexture.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/BitmapCache.h"

using spd::Ref;
using spd::makeRef;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::ShadowBox;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    AfterImageSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    GuardianSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    NecroSkeletonSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Archs;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::GradientTexture;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::TitleBackground;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::NinePatch;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::BitmapCache;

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
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkEqU32(uint32_t got, uint32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got 0x%08X, want 0x%08X)\n", what,
		             static_cast<unsigned>(got), static_cast<unsigned>(want));
		++g_failures;
	}
}

// Exposes the protected animation slots of a sprite.
template <class T>
class SpriteProbe : public T {
public:
	using T::T;

	Ref<MovieClip::Animation> currentAnim() const { return this->curAnim; }
	Ref<MovieClip::Animation> idleAnim() const { return this->idle_; }
};

// Exposes the protected Window pieces the test inspects.
class ProbeWindow : public Window {
public:
	ProbeWindow(int w, int h) : Window(w, h) {}

	NinePatch* chromePatch() const { return chrome.get(); }
	ShadowBox* shadowBox() const { return shadow.get(); }
};

// Fake asset source: sheet name -> pixel size (same pattern as
// test_wave39_sprites.cpp).
std::map<std::string, std::pair<int, int>>& sheetSizes() {
	static std::map<std::string, std::pair<int, int>> sizes;
	return sizes;
}

std::shared_ptr<Bitmap> fakeLoader(const std::string& assetName) {
	const auto it = sheetSizes().find(assetName);
	if (it == sheetSizes().end()) {
		return nullptr;
	}
	return std::make_shared<Bitmap>(it->second.first, it->second.second);
}

// Real Java PNG dimensions for the sheets this test slices.
void installFakeSheets() {
	sheetSizes()[Assets::Sprites::STATUE] = {256, 64};
	sheetSizes()[Assets::Sprites::SKELETON] = {256, 32};
	sheetSizes()[Assets::Sprites::ROGUE] = {256, 128};
	sheetSizes()[Assets::Sprites::WARRIOR] = {256, 128};
	sheetSizes()[Assets::Interfaces::SHADOW] = {4, 4};
}

// Emitter probe: exposes the blend flag and counts factory calls.
class BlendFactory : public Emitter::Factory {
public:
	bool light = false;
	int emitted = 0;

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)emitter;
		(void)index;
		(void)x;
		(void)y;
		++emitted;
	}

	bool lightMode() const override { return light; }
};

class BlendProbe : public Emitter {
public:
	bool lightModeForTest() const { return lightMode; }
};

Ref<PixelScene> g_scene;

Ref<Scene> sceneFactory() {
	g_scene = makeRef<PixelScene>();
	return g_scene;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();  // first frame: Camera.reset() + the scene is created

	BitmapCache::setLoader(&fakeLoader);
	installFakeSheets();
	Texture::clear();

	// ---------------------------------------- 1: GuardianSprite
	{
		SpriteProbe<GuardianSprite> guardian;

		check(guardian.texture == Texture::get(Assets::Sprites::STATUE),
		      "GuardianSprite uses the statue sheet");
		checkNear(guardian.width, 12.0f, "a guardian frame is 12px wide");
		checkNear(guardian.height, 15.0f, "a guardian frame is 15px tall");

		const Ref<MovieClip::Animation> idle = guardian.idleAnim();
		check(idle != nullptr && idle->frames.size() == 7,
		      "guardian idle keeps StatueSprite's 7 frames");
		if (idle != nullptr && idle->frames.size() == 7) {
			// Java: idle.frames( frames, 0, 0, 0, 0, 0, 1, 1 ) on a 12x15
			// grid over 256x64.
			checkNear(idle->frames[0].right, 12.0f / 256.0f,
			          "guardian idle frame 0 right UV");
			checkNear(idle->frames[0].bottom, 15.0f / 64.0f,
			          "guardian idle frame 0 bottom UV");
			checkNear(idle->frames[5].left, 12.0f / 256.0f,
			          "guardian idle frame 5 is the second cell");
		}

		// Java: tint( 0, 0, 1, 0.2f ).
		checkNear(guardian.rm, 0.8f, "the guardian tint lowers the colour scale");
		checkNear(guardian.ra, 0.0f, "the guardian tint adds no red");
		checkNear(guardian.ba, 0.2f, "the guardian tint adds blue");

		guardian.resetColor();
		checkNear(guardian.rm, 0.8f, "resetColor re-applies the guardian tint");
		checkNear(guardian.ba, 0.2f, "resetColor re-applies the blue");
	}

	// ---------------------------------------- 2: NecroSkeletonSprite
	{
		SpriteProbe<NecroSkeletonSprite> skeleton;

		check(skeleton.texture == Texture::get(Assets::Sprites::SKELETON),
		      "NecroSkeletonSprite uses the skeleton sheet");
		checkNear(skeleton.width, 12.0f, "a skeleton frame is 12px wide");
		checkNear(skeleton.height, 15.0f, "a skeleton frame is 15px tall");

		const Ref<MovieClip::Animation> idle = skeleton.idleAnim();
		check(idle != nullptr && idle->frames.size() == 16,
		      "the necro skeleton keeps SkeletonSprite's idle table");

		// Java: brightness( 0.75f ).
		checkNear(skeleton.rm, 0.75f, "brightness dims the skeleton");
		checkNear(skeleton.gm, 0.75f, "brightness dims green");
		checkNear(skeleton.bm, 0.75f, "brightness dims blue");
		checkNear(skeleton.ra, 0.0f, "brightness adds no red");

		skeleton.resetColor();
		checkNear(skeleton.rm, 0.75f, "resetColor re-applies the brightness");
	}

	// ---------------------------------------- 3: AfterImageSprite
	{
		SpriteProbe<AfterImageSprite> image;

		// Dungeon.hero is null, so MirrorSprite falls back to the warrior.
		check(image.texture == Texture::get(Assets::Sprites::WARRIOR),
		      "AfterImageSprite has no hero: warrior sheet");
		checkNear(image.width, 12.0f, "an afterimage frame is 12px wide");
		checkNear(image.height, 15.0f, "an afterimage frame is 15px tall");

		// MirrorSprite's constructor already ran updateArmor( 0 ).
		const Ref<MovieClip::Animation> tier0 = image.idleAnim();
		check(tier0 != nullptr && !tier0->frames.empty(),
		      "the afterimage has an idle animation");
		if (tier0 != nullptr && !tier0->frames.empty()) {
			checkNear(tier0->frames[0].top, 0.0f,
			          "tier 0 idle sits on the first hero band");
		}

		// Java: updateArmor( 6 ) -- we can assume heroic armor.
		image.updateArmor();
		const Ref<MovieClip::Animation> tier6 = image.idleAnim();
		check(tier6 != nullptr && !tier6->frames.empty(),
		      "updateArmor rebuilds the idle animation");
		if (tier6 != nullptr && !tier6->frames.empty()) {
			// tiers(): full-width 15px bands over the 256x128 rogue sheet.
			checkNear(tier6->frames[0].top, 90.0f / 128.0f,
			          "the afterimage sits on tier 6's band");
			checkNear(tier6->frames[0].bottom, 105.0f / 128.0f,
			          "a tier-6 frame is 15px tall");
			checkNear(tier6->frames[0].right, 12.0f / 256.0f,
			          "a tier-6 frame is 12px wide");
		}

		// Java: alpha( 0.6f ) in resetColor().
		image.resetColor();
		checkNear(image.alpha(), 0.6f, "resetColor applies the 0.6 alpha");
	}

	// ---------------------------------------- 3b: AfterImageSprite fade
	{
		Game::elapsed = 1.0f;

		Ref<Group> parent = makeRef<Group>();
		Ref<AfterImageSprite> sprite = makeRef<AfterImageSprite>();
		parent->add(sprite);
		sprite->resetColor();
		checkNear(sprite->alpha(), 0.6f, "the fading sprite starts at 0.6");

		sprite->die();
		checkNear(sprite->alpha(), 0.6f,
		          "die() does not interrupt the animation");

		parent->update();  // 1 of 3 seconds
		checkNear(sprite->alpha(), 0.4f, "the fade is one third done");
		parent->update();  // 2 of 3
		checkNear(sprite->alpha(), 0.2f, "the fade is two thirds done");
		check(sprite->exists, "the sprite still exists during the fade");

		parent->update();  // 3 of 3
		check(!sprite->exists, "the completed fade erases the sprite");
		check(sprite->parent == nullptr, "the completed fade detaches it");

		Game::elapsed = 0.0f;
	}

	// ---------------------------------------- 3c: Mob sprite registry
	{
		using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
		    mobs::Necromancer;
		using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
		    traps::GuardianTrap;

		Ref<GuardianTrap::Guardian> guardian =
		    makeRef<GuardianTrap::Guardian>();
		check(guardian->spriteClass != nullptr &&
		          std::strcmp(guardian->spriteClass,
		                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
		                      "GuardianSprite") == 0,
		      "the guardian trap names GuardianSprite");

		CharSprite* guardianSprite = guardian->sprite();
		check(guardianSprite != nullptr,
		      "Guardian::sprite() returns the registered GuardianSprite");
		check(guardian->sprite() == guardianSprite,
		      "repeated sprite() calls share the session instance");
		if (guardianSprite != nullptr) {
			check(guardianSprite->texture ==
			          Texture::get(Assets::Sprites::STATUE),
			      "the guardian sprite keeps the statue sheet");
			checkNear(guardianSprite->width, 12.0f,
			          "the guardian sprite is 12px wide");
			checkNear(guardianSprite->height, 15.0f,
			          "the guardian sprite is 15px tall");
			checkNear(guardianSprite->ba, 0.2f,
			          "the guardian sprite carries its blue tint");
		}

		Ref<Necromancer::NecroSkeleton> skeleton =
		    makeRef<Necromancer::NecroSkeleton>();
		CharSprite* skeletonSprite = skeleton->sprite();
		check(skeletonSprite != nullptr,
		      "NecroSkeleton::sprite() returns the registered sprite");
		if (skeletonSprite != nullptr) {
			check(skeletonSprite->texture ==
			          Texture::get(Assets::Sprites::SKELETON),
			      "the necro skeleton keeps the skeleton sheet");
			checkNear(skeletonSprite->rm, 0.75f,
			          "the necro skeleton is dimmed");
		}

		// Java's Mob.sprite() is Reflection.newInstance: a fresh instance.
		Ref<CharSprite> fresh = skeleton->newSprite();
		check(fresh != nullptr && fresh.get() != skeletonSprite,
		      "newSprite() creates a fresh instance, not the session one");

		// An unregistered spriteClass yields null instead of a refusal.
		guardian->spriteClass =
		    "com.shatteredpixel.shatteredpixeldungeon.sprites.NotPortedSprite";
		check(guardian->newSprite() == nullptr,
		      "an unregistered spriteClass yields null");
	}

	// ---------------------------------------- 4: Window drop shadow
	{
		check(g_scene != nullptr, "scene factory ran");
		check(PixelScene::uiCamera != nullptr, "uiCamera exists");

		auto wnd = makeRef<ProbeWindow>(100, 60);
		g_scene->add(wnd);

		ShadowBox* shadow = wnd->shadowBox();
		NinePatch* chrome = wnd->chromePatch();
		spd::game::com::watabou::noosa::Camera* cam = wnd->camera();

		check(shadow != nullptr, "the window owns a ShadowBox");
		check(chrome != nullptr, "the window owns its chrome");
		check(cam != nullptr, "the window owns its camera");
		if (shadow == nullptr || chrome == nullptr || cam == nullptr) {
			game.destroy();
			return 1;
		}

		check(shadow->texture() == Texture::get(Assets::Interfaces::SHADOW),
		      "the shadow uses interfaces/shadow.png");
		checkEq(shadow->marginLeft(), 1, "the shadow patch margin is 1");
		checkNear(shadow->scale.x, ShadowBox::SIZE,
		          "the shadow patch scale is SIZE");
		checkNear(shadow->am, 0.5f, "the shadow is half transparent");

		const float zoom = cam->zoom;
		checkNear(shadow->x, static_cast<float>(cam->x) / zoom - ShadowBox::SIZE,
		          "the shadow starts SIZE left of the camera");
		checkNear(shadow->y, static_cast<float>(cam->y) / zoom - ShadowBox::SIZE,
		          "the shadow starts SIZE above the camera");
		checkNear(shadow->width,
		          (chrome->width + ShadowBox::SIZE * 2) / ShadowBox::SIZE,
		          "the shadow is the chrome plus SIZE on both sides");
		checkNear(shadow->height,
		          (chrome->height + ShadowBox::SIZE * 2) / ShadowBox::SIZE,
		          "the shadow height follows the chrome");

		// offset() re-places the shadow exactly like Java's boxRect call.
		wnd->offset(15, -10);
		checkNear(shadow->x, static_cast<float>(cam->x) / zoom - ShadowBox::SIZE,
		          "the shadow follows the x offset");
		checkNear(shadow->y, static_cast<float>(cam->y) / zoom - ShadowBox::SIZE,
		          "the shadow follows the y offset");

		wnd->hide();
	}

	// ---------------------------------------- 5: Emitter blend/revive
	{
		Game::elapsed = 0.1f;
		BlendFactory factory;
		BlendProbe emitter;

		factory.light = true;
		emitter.startDelayed(&factory, 0.5f, 1, 0.0f);
		check(emitter.lightModeForTest(), "a light-mode factory is captured");

		factory.light = false;
		emitter.startDelayed(&factory, 0.5f, 1, 0.0f);
		check(!emitter.lightModeForTest(),
		      "a normal factory switches the blend state back");

		factory.light = true;
		emitter.startDelayed(&factory, 0.5f, 1, 0.0f);
		emitter.visible = false;
		emitter.fillTarget = false;
		emitter.autoKill = false;
		emitter.kill();
		emitter.revive();
		check(emitter.lightModeForTest(),
		      "revive keeps the last blend mode (Java does not reset it)");
		check(emitter.visible && emitter.fillTarget && emitter.autoKill,
		      "revive restores the re-arm defaults");
		check(emitter.exists && emitter.alive, "revive restores the lifetime");

		// A revived emitter still works: one spawn for a one-shot burst.
		factory.emitted = 0;
		emitter.start(&factory, 0.0f, 1);
		emitter.update();
		checkEq(factory.emitted, 1, "the revived emitter emits again");

		Game::elapsed = 0.0f;
	}

	// ---------------------------------------- 6: GradientTexture
	{
		const Ref<spd::game::com::watabou::noosa::Image> ramp =
		    GradientTexture::create({0x00000000u, 0xFFFFFFFFu});
		check(ramp != nullptr && ramp->texture != nullptr,
		      "the gradient creates a texture");
		if (ramp != nullptr && ramp->texture != nullptr) {
			checkEq(ramp->texture->width(), GradientTexture::kRows,
			        "the gradient keeps Java's N x 1 orientation (width)");
			checkEq(ramp->texture->height(), 1,
			        "the gradient is one texel tall");
			checkNear(ramp->width, static_cast<float>(GradientTexture::kRows),
			          "the image is kRows wide");
			checkNear(ramp->height, 1.0f, "the image is one texel tall");

			const Bitmap& bitmap = ramp->texture->bitmap();
			checkEqU32(bitmap.get(0, 0), 0x00000000u,
			           "the first texel is the first stop");
			checkEqU32(bitmap.get(GradientTexture::kRows - 1, 0),
			           0xFFFFFFFFu, "the last texel is the last stop");
			// Per-channel straight-alpha lerp: row 127 is 127/255 of the way
			// from 0x00 to 0xFF, rounded half up.
			checkEqU32(bitmap.get(127, 0), 0x7F7F7F7Fu,
			           "the ramp interpolates every channel");
			checkEqU32(bitmap.get(128, 0), 0x80808080u,
			           "the ramp is symmetric around the middle");
		}

		const Ref<spd::game::com::watabou::noosa::Image> solid =
		    GradientTexture::create({0xFF123456u});
		check(solid != nullptr && solid->texture != nullptr,
		      "a single-colour gradient is still a texture");
		if (solid != nullptr && solid->texture != nullptr) {
			const Bitmap& bitmap = solid->texture->bitmap();
			checkEqU32(bitmap.get(0, 0), 0xFF123456u,
			           "the single colour fills the first texel");
			checkEqU32(bitmap.get(GradientTexture::kRows - 1, 0),
			           0xFF123456u, "the single colour fills the last texel");
		}

		// The overlays keep Java's geometry: the darkness quad covers the
		// component exactly. Archs.layout: scale.x = height/kRows (Java: /5),
		// scale.y = width, x = width; angle 90 turns the kRows x 1 ramp into a
		// kRows*scale.x tall, 1*scale.y wide overlay.
		Ref<Archs> archs = makeRef<Archs>();
		archs->setSize(200.0f, 100.0f);
		const Ref<spd::game::com::watabou::noosa::Gizmo> archDarkness =
		    archs->get(2);
		check(archDarkness != nullptr, "Archs adds its darkness overlay");
		if (archDarkness != nullptr) {
			auto* darkness =
			    static_cast<spd::game::com::watabou::noosa::Image*>(
			        archDarkness.get());
			checkNear(darkness->x, 200.0f, "Archs darkness starts at the right edge");
			checkNear(darkness->scale.x,
			          100.0f / static_cast<float>(GradientTexture::kRows),
			          "Archs divides the height by the baked resolution");
			checkNear(darkness->scale.y, 200.0f,
			          "Archs scales the ramp across the width");
			checkNear(darkness->width * darkness->scale.x, 100.0f,
			          "the rotated darkness is exactly the component tall");
			checkNear(darkness->height * darkness->scale.y, 200.0f,
			          "the rotated darkness is exactly the component wide");
		}

		TitleBackground::reset();
		Ref<TitleBackground> title = makeRef<TitleBackground>(480, 320);
		const Ref<spd::game::com::watabou::noosa::Gizmo> titleDarkness =
		    title->get(1);
		check(titleDarkness != nullptr, "TitleBackground adds its darkness overlay");
		if (titleDarkness != nullptr) {
			auto* darkness =
			    static_cast<spd::game::com::watabou::noosa::Image*>(
			        titleDarkness.get());
			checkNear(darkness->x, 480.0f,
			          "TitleBackground darkness starts at the right edge");
			checkNear(darkness->scale.x,
			          320.0f / static_cast<float>(GradientTexture::kRows),
			          "TitleBackground divides the height by the baked resolution");
			checkNear(darkness->scale.y, 480.0f,
			          "TitleBackground scales the ramp across the width");
		}
		TitleBackground::reset();
	}

	BitmapCache::setLoader(nullptr);
	BitmapCache::clear();
	Texture::clear();

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave40_render: all %d checks passed\n", g_checks);
	return 0;
}
