// Wave 67 lane B tests: sprite film caches must upgrade after a late asset
// loader install, and the films must keep Java's frame geometry.
//
// WHAT THIS PINS
//  1. Every Assets.Sprites.* sheet name is an entry in asset_manifest.h.
//  2. HeroSprite::tiers(): with no loader the documented headless fallback is
//     returned (and the miss is NOT cached); installing the loader afterwards
//     upgrades the very next call to the real rogue sheet, with Java's
//     full-width 15px band geometry. This is the retrying pattern
//     (ui::uiAtlas()'s rule) applied to the one function-local sprite film
//     cache -- a placeholder film must never become permanent.
//  3. Frame geometry for two sprites with different cell shapes:
//     RatSprite 16x15 cells over 256x64, SentrySprite.Red 8x15 cells over
//     32x16 (a non-square frame on a one-row sheet).
//
// Headless: no assets are staged; a fake BitmapCache loader serves the sheets
// the test needs at the sizes of the real Java PNGs.

#include <cstddef>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "compat/asset_manifest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/BitmapCache.h"

using spd::Ref;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    HeroSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    RatSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    SentrySprite;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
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

// One animation frame's normalized rectangle, compared field by field.
void checkFrame(const Ref<MovieClip::Animation>& anim, std::size_t index,
                float left, float top, float right, float bottom,
                const char* what) {
	++g_checks;
	if (anim == nullptr || anim->frames.size() <= index) {
		std::fprintf(stderr, "FAIL: %s (no frame %d)\n", what,
		             static_cast<int>(index));
		++g_failures;
		return;
	}
	const spd::game::com::watabou::utils::RectF& frame = anim->frames[index];
	const bool ok = frame.left == left && frame.top == top &&
	                frame.right == right && frame.bottom == bottom;
	if (!ok) {
		std::fprintf(stderr,
		             "FAIL: %s (got %f,%f,%f,%f want %f,%f,%f,%f)\n", what,
		             static_cast<double>(frame.left),
		             static_cast<double>(frame.top),
		             static_cast<double>(frame.right),
		             static_cast<double>(frame.bottom),
		             static_cast<double>(left), static_cast<double>(top),
		             static_cast<double>(right), static_cast<double>(bottom));
		++g_failures;
	}
}

// Fake asset source: sheet name -> pixel size. Unknown names fail the load
// exactly like a missing staged file.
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

// Exposes the protected animation slots.
template <class T>
class Probe : public T {
public:
	using T::T;

	Ref<MovieClip::Animation> idleAnim() const { return this->idle_; }
	Ref<MovieClip::Animation> currentAnim() const { return this->curAnim; }
};

// Every Assets.Sprites.* constant, in Assets.h order: each must be served by
// the asset manifest (the file the HAL loader resolves through).
const char* const kSpriteSheets[] = {
    Assets::Sprites::ITEMS,
    Assets::Sprites::ITEM_ICONS,
    Assets::Sprites::WARRIOR,
    Assets::Sprites::MAGE,
    Assets::Sprites::ROGUE,
    Assets::Sprites::HUNTRESS,
    Assets::Sprites::DUELIST,
    Assets::Sprites::CLERIC,
    Assets::Sprites::AVATARS,
    Assets::Sprites::PET,
    Assets::Sprites::AMULET,
    Assets::Sprites::RAT,
    Assets::Sprites::BRUTE,
    Assets::Sprites::SPINNER,
    Assets::Sprites::DM300,
    Assets::Sprites::WRAITH,
    Assets::Sprites::UNDEAD,
    Assets::Sprites::KING,
    Assets::Sprites::PIRANHA,
    Assets::Sprites::EYE,
    Assets::Sprites::GNOLL,
    Assets::Sprites::CRAB,
    Assets::Sprites::GOO,
    Assets::Sprites::SWARM,
    Assets::Sprites::SKELETON,
    Assets::Sprites::SHAMAN,
    Assets::Sprites::THIEF,
    Assets::Sprites::TENGU,
    Assets::Sprites::SHEEP,
    Assets::Sprites::KEEPER,
    Assets::Sprites::BAT,
    Assets::Sprites::ELEMENTAL,
    Assets::Sprites::MONK,
    Assets::Sprites::WARLOCK,
    Assets::Sprites::GOLEM,
    Assets::Sprites::STATUE,
    Assets::Sprites::SUCCUBUS,
    Assets::Sprites::SCORPIO,
    Assets::Sprites::FISTS,
    Assets::Sprites::YOG,
    Assets::Sprites::LARVA,
    Assets::Sprites::GHOST,
    Assets::Sprites::MAKER,
    Assets::Sprites::TROLL,
    Assets::Sprites::IMP,
    Assets::Sprites::RATKING,
    Assets::Sprites::BEE,
    Assets::Sprites::MIMIC,
    Assets::Sprites::ROT_LASH,
    Assets::Sprites::ROT_HEART,
    Assets::Sprites::GUARD,
    Assets::Sprites::WARDS,
    Assets::Sprites::GUARDIAN,
    Assets::Sprites::SLIME,
    Assets::Sprites::SNAKE,
    Assets::Sprites::NECRO,
    Assets::Sprites::GHOUL,
    Assets::Sprites::RIPPER,
    Assets::Sprites::SPAWNER,
    Assets::Sprites::DM100,
    Assets::Sprites::PYLON,
    Assets::Sprites::DM200,
    Assets::Sprites::LOTUS,
    Assets::Sprites::NINJA_LOG,
    Assets::Sprites::SPIRIT_HAWK,
    Assets::Sprites::SENTRY,
    Assets::Sprites::CRYSTAL_WISP,
    Assets::Sprites::CRYSTAL_GUARDIAN,
    Assets::Sprites::CRYSTAL_SPIRE,
    Assets::Sprites::GNOLL_GUARD,
    Assets::Sprites::GNOLL_SAPPER,
    Assets::Sprites::GNOLL_GEOMANCER,
    Assets::Sprites::FUNGAL_SPINNER,
    Assets::Sprites::FUNGAL_SENTRY,
    Assets::Sprites::FUNGAL_CORE,
    Assets::Sprites::VAULT_TOKENS_DOOR,
    Assets::Sprites::VAULT_MIRROR,
    Assets::Sprites::VAULT_BOSS_ELEMENTAL,
};

}  // namespace

int main() {
	BitmapCache::clear();
	Texture::clear();
	BitmapCache::setLoader(nullptr);

	// -------------------------------------------- 1: sheets are in the manifest
	for (const char* const sheet : kSpriteSheets) {
		++g_checks;
		if (spd::compat::findAsset(sheet) == nullptr) {
			std::fprintf(stderr, "FAIL: %s is not in the asset manifest\n",
			             sheet);
			++g_failures;
		}
	}
	check(spd::compat::findAsset("sprites/no_such_sheet.png") == nullptr,
	      "an unknown sheet name is not in the manifest");

	// ---------------------------- 2: HeroSprite::tiers() late-install upgrade
	{
		// No loader yet: the fallback is returned, twice -- the miss is not
		// cached as final.
		const TextureFilm before = HeroSprite::tiers();
		check(before.texWidth() == HeroSprite::FRAME_WIDTH * 128,
		      "tiers() falls back before the loader is installed");
		check(before.get(1) != nullptr, "the fallback still has band 1");
		const TextureFilm beforeAgain = HeroSprite::tiers();
		check(beforeAgain.texWidth() == before.texWidth(),
		      "a failed tiers() lookup is retried, not cached");

		// Install the loader (rogue.png is 256x128, like the Java sheet).
		sheetSizes()[Assets::Sprites::ROGUE] = {256, 128};
		BitmapCache::setLoader(&fakeLoader);
		check(BitmapCache::hasLoader(), "the fake loader is installed");

		const TextureFilm after = HeroSprite::tiers();
		check(after.texWidth() == 256,
		      "tiers() upgrades to the real rogue sheet after install");
		check(after.get(1) != nullptr, "the real film has band 1");
		if (after.get(1) != nullptr) {
			checkNear(after.get(1)->top, 15.0f / 128.0f,
			          "band 1 starts one Java frame down");
			checkNear(after.get(1)->height(), 15.0f / 128.0f,
			          "a band is one Java frame high");
			checkNear(after.get(1)->width(), 1.0f,
			          "a band spans the full sheet width");
		}
		check(after.get(6) != nullptr, "the heroic band 6 exists");

		// Once resolved the film stays cached (same geometry next call).
		check(HeroSprite::tiers().texWidth() == 256,
		      "the resolved tier film stays cached");

		// avatar() applies the tier band to the hero sheet: Java's
		// uvRect(1, 0, 12, 15) shifted by the band origin.
		const Ref<spd::game::com::watabou::noosa::Image> avatar =
		    HeroSprite::avatar(
		        spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
		            hero::HeroClass::ROGUE,
		        1);
		check(avatar != nullptr && avatar->texture != nullptr,
		      "avatar() resolves the rogue sheet");
		if (avatar != nullptr) {
			checkNear(avatar->frame().left, 1.0f / 256.0f,
			          "avatar frame starts one texel in");
			checkNear(avatar->frame().top, 15.0f / 128.0f,
			          "avatar frame sits on band 1");
			checkNear(avatar->frame().right, 12.0f / 256.0f,
			          "avatar frame is 11 texels wide");
			checkNear(avatar->frame().bottom, 30.0f / 128.0f,
			          "avatar frame is one frame tall");
		}
	}

	// ------------------------------------- 3: frame geometry for two sprites
	{
		// Rat: 16x15 cells over the real 256x64 rat sheet.
		sheetSizes()[Assets::Sprites::RAT] = {256, 64};
		Probe<RatSprite> rat;
		check(rat.texture == Texture::get(Assets::Sprites::RAT),
		      "RatSprite uses sprites/rat.png");
		const Ref<MovieClip::Animation> ratIdle = rat.currentAnim();
		check(ratIdle != nullptr, "RatSprite plays its idle animation");
		// idle ids {0,0,0,1}: frames[3] is cell (1,0).
		checkFrame(ratIdle, 3, 16.0f / 256.0f, 0.0f, 32.0f / 256.0f,
		           15.0f / 64.0f, "rat idle frame 1 UVs");
		checkNear(rat.width, 16.0f, "a rat frame is 16px wide");
		checkNear(rat.height, 15.0f, "a rat frame is 15px tall");

		// Sentry: Java's uvRect(ofs*8, 0, (ofs+1)*8, 15) is the 8x15 cell
		// `ofs` of the 32x16 sentry sheet (4 columns, 1 row).
		sheetSizes()[Assets::Sprites::SENTRY] = {32, 16};
		Probe<SentrySprite::Red> sentry;
		check(sentry.texture == Texture::get(Assets::Sprites::SENTRY),
		      "SentrySprite.Red uses sprites/sentry.png");
		const Ref<MovieClip::Animation> sentryIdle = sentry.currentAnim();
		check(sentryIdle != nullptr, "SentrySprite.Red plays its idle cell");
		checkFrame(sentryIdle, 0, 0.0f, 0.0f, 8.0f / 32.0f, 15.0f / 16.0f,
		           "sentry cell 0 UVs");
		checkNear(sentry.width, 8.0f, "a sentry frame is 8px wide");
		checkNear(sentry.height, 15.0f, "a sentry frame is 15px tall");
	}

	BitmapCache::setLoader(nullptr);
	BitmapCache::clear();
	Texture::clear();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave67_sprite_films: all %d checks passed\n", g_checks);
	return 0;
}
