// Wave 39 lane A tests: sprite sheets wired to the asset pipeline.
//
// WHAT THIS PINS
//  1. Sheet-name -> manifest resolution: every Assets.Sprites.* path the sheet
//     loader serves is an entry in asset_manifest.h (and an unknown path is
//     not).
//  2. Texture::get: no loader -> null; a loader -> one cached Texture per
//     asset name (BitmapCache is hit once); a failed load is NOT cached, so a
//     later success still loads.
//  3. CharSprite::sheet(): with a real sheet the film slices the sheet (rat:
//     16x15 cells over 256x64 -> 16 columns), so frame ids map to the exact
//     Java UV rectangle and the sprite gets the Java pixel size (16x15).
//  4. Headless fallback: an unavailable sheet leaves the texture null and the
//     synthetic SpritesAMFrames grid keeps the exact frame size.
//  5. HeroSprite: the warrior's own sheet is picked for texture/avatar, while
//     tiers() slices the shared rogue sheet into full-width armor bands.
//  6. Mob::sprite(): the dotted spriteClass name maps to the real C++ sprite
//     (checked through the sheet the sprite loads), the same instance is
//     returned twice, and the factory works for more than one mob class.

#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "compat/asset_manifest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredBrute.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BannerSprites.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SheepSprite.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/BitmapCache.h"

using spd::Ref;
using spd::makeRef;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Gnoll;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Rat;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::HeroSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::RatSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::BannerSprites;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::FloatingText;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Speck;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::SpellSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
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

// Minimal concrete Level: setSize() fills the arrays the sprite maths reads.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave39Level";
	}
};

// Fake asset source: sheet name -> pixel size. Unknown names fail the load
// exactly like a missing staged file. Entries can be added at run time to pin
// the "a failed load is not cached" rule.
std::map<std::string, std::pair<int, int>>& sheetSizes() {
	static std::map<std::string, std::pair<int, int>> sizes;
	return sizes;
}

int g_loads = 0;
std::string g_lastRequested;

std::shared_ptr<Bitmap> fakeLoader(const std::string& assetName) {
	++g_loads;
	g_lastRequested = assetName;
	const auto it = sheetSizes().find(assetName);
	if (it == sheetSizes().end()) {
		return nullptr;
	}
	return std::make_shared<Bitmap>(it->second.first, it->second.second);
}

// Dungeon::HeroCharProvider is a plain function pointer, so the hero under
// test is held in a file-scope pointer (same pattern as the other UI tests).
Hero* g_hero = nullptr;

spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char*
heroCharProvider() {
	return g_hero;
}

Ref<TestLevel> installLevel(int width, int height) {
	Ref<TestLevel> level = makeRef<TestLevel>();
	level->setSize(width, height);
	Dungeon::level = level;
	return level;
}

// Exposes the protected animation slots.
template <class T>
class Probe : public T {
public:
	using T::T;

	Ref<MovieClip::Animation> idleAnim() const { return this->idle_; }
	Ref<MovieClip::Animation> currentAnim() const { return this->curAnim; }
};

// Fake sheet sizes matching the real Java PNGs for the sheets this test uses.
void installFakeSheets() {
	sheetSizes()[Assets::Sprites::RAT] = {256, 64};       // real rat.png
	sheetSizes()[Assets::Sprites::ROGUE] = {256, 128};    // real rogue.png
	sheetSizes()[Assets::Sprites::WARRIOR] = {256, 128};  // real warrior.png
	sheetSizes()[Assets::Sprites::GNOLL] = {256, 128};
	sheetSizes()[Assets::Sprites::BRUTE] = {256, 128};
	sheetSizes()[Assets::Interfaces::BANNERS] = {480, 225};
	sheetSizes()[Assets::Effects::TEXT_ICONS] = {160, 16};
	sheetSizes()[Assets::Effects::SPECKS] = {112, 112};
	sheetSizes()[Assets::Effects::SPELL_ICONS] = {128, 64};
}

}  // namespace

int main() {
	// -------------------------------------------- 1: sheet name -> manifest
	{
		check(spd::compat::findAsset(Assets::Sprites::RAT) != nullptr,
		      "sprites/rat.png is in the asset manifest");
		check(spd::compat::findAsset(Assets::Sprites::WARRIOR) != nullptr,
		      "sprites/warrior.png is in the asset manifest");
		check(spd::compat::findAsset(Assets::Sprites::ROGUE) != nullptr,
		      "sprites/rogue.png is in the asset manifest");
		check(spd::compat::findAsset(Assets::Effects::TEXT_ICONS) != nullptr,
		      "effects/text_icons.png is in the asset manifest");
		check(spd::compat::findAsset("sprites/no_such_sheet.png") == nullptr,
		      "an unknown sheet name is not in the manifest");
	}

	// -------------------------------------------- 2: Texture::get contract
	{
		BitmapCache::clear();
		Texture::clear();
		BitmapCache::setLoader(nullptr);

		check(!BitmapCache::hasLoader(), "no asset loader before installing one");
		check(Texture::get(Assets::Sprites::RAT) == nullptr,
		      "without a loader Texture::get is null (headless)");

		installFakeSheets();
		BitmapCache::setLoader(&fakeLoader);
		check(BitmapCache::hasLoader(), "the fake loader is installed");

		g_loads = 0;
		Ref<Texture> rat = Texture::get(Assets::Sprites::RAT);
		check(rat != nullptr, "Texture::get loads the rat sheet");
		check(rat->width() == 256 && rat->height() == 64,
		      "the rat sheet keeps the HAL bitmap size");
		check(g_lastRequested == Assets::Sprites::RAT,
		      "the manifest name is what reaches the loader");
		check(g_loads == 1, "one load for the first request");

		Ref<Texture> again = Texture::get(Assets::Sprites::RAT);
		check(again == rat, "the same asset returns the cached Texture");
		check(g_loads == 1, "the cached Texture does not reload");
		check(Texture::contains(Assets::Sprites::RAT),
		      "TextureCache.contains sees the cached asset");

		// A failed load is not cached: retry after the asset appears.
		g_loads = 0;
		check(Texture::get(Assets::Sprites::BAT) == nullptr,
		      "an unavailable sheet is null");
		check(!Texture::contains(Assets::Sprites::BAT),
		      "a failed load is not cached");
		sheetSizes()[Assets::Sprites::BAT] = {256, 128};
		check(Texture::get(Assets::Sprites::BAT) != nullptr,
		      "the retry loads once the asset exists");
		check(g_loads == 2, "the failure did not hide the later load");
	}

	// -------------------------------------------- 3: rat sheet geometry
	{
		Probe<RatSprite> rat;
		check(rat.texture == Texture::get(Assets::Sprites::RAT),
		      "RatSprite uses sprites/rat.png");

		// Java: new TextureFilm( texture, 16, 15 ) over 256x64 -> 16x4 cells.
		const Ref<MovieClip::Animation> idle = rat.currentAnim();
		check(idle != nullptr, "RatSprite plays its idle animation");
		check(idle != nullptr && idle->frames.size() == 4, "rat idle has 4 frames");
		checkNear(rat.width, 16.0f, "a rat frame is 16px wide");
		checkNear(rat.height, 15.0f, "a rat frame is 15px tall");
		if (idle != nullptr && idle->frames.size() == 4) {
			// idle ids {0,0,0,1}: frame id 1 is the second cell of row 0.
			checkNear(idle->frames[3].left, 16.0f / 256.0f,
			          "rat idle frame 1 left UV");
			checkNear(idle->frames[3].top, 0.0f, "rat idle frame 1 top UV");
			checkNear(idle->frames[3].right, 32.0f / 256.0f,
			          "rat idle frame 1 right UV");
			checkNear(idle->frames[3].bottom, 15.0f / 64.0f,
			          "rat idle frame 1 bottom UV");
			checkNear(idle->frames[0].width() * 256.0f, 16.0f,
			          "a frame id spans exactly one 16px cell");
		}
	}

	// -------------------------------------------- 4: headless fallback
	{
		// SheepSprite resolves sprites/sheep.png: available now (section 2
		// added it), so use an asset that stays unavailable instead.
		sheetSizes().erase(Assets::Sprites::SHEEP);
		Texture::clear();

		// Construct a sprite whose sheet cannot load.
		Probe<spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
		          sprites::SheepSprite>
		    sheep;
		const Ref<MovieClip::Animation> anim = sheep.currentAnim();
		check(sheep.texture == nullptr,
		      "an unavailable sheet leaves the texture null");
		check(anim != nullptr,
		      "the animation is still built from the fallback film");
		if (anim != nullptr && !anim->frames.empty()) {
			// The synthetic grid keeps the exact frame size: a 16x15 cell on
			// the 128-column placeholder sheet.
			checkNear(anim->frames[0].width(), 1.0f / 128.0f,
			          "the fallback film keeps the exact frame width");
			checkNear(anim->frames[0].height(), 1.0f / 128.0f,
			          "the fallback film keeps the exact frame height");
		}
	}

	// -------------------------------------------- 5: hero sheets
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<Hero> hero = makeRef<Hero>();
		hero->heroClass = HeroClass::WARRIOR;
		Dungeon::hero = hero;
		g_hero = hero.get();
		Dungeon::setHeroCharProvider(&heroCharProvider);

		check(std::strcmp(HeroSprite::sheetFor(HeroClass::WARRIOR),
		                  Assets::Sprites::WARRIOR) == 0,
		      "warrior sheet is sprites/warrior.png");
		check(std::strcmp(HeroSprite::sheetFor(HeroClass::MAGE),
		                  Assets::Sprites::MAGE) == 0,
		      "mage sheet is sprites/mage.png");
		check(std::strcmp(HeroSprite::sheetFor(HeroClass::ROGUE),
		                  Assets::Sprites::ROGUE) == 0,
		      "rogue sheet is sprites/rogue.png");
		check(std::strcmp(HeroSprite::sheetFor(HeroClass::HUNTRESS),
		                  Assets::Sprites::HUNTRESS) == 0,
		      "huntress sheet is sprites/huntress.png");
		check(std::strcmp(HeroSprite::sheetFor(HeroClass::DUELIST),
		                  Assets::Sprites::DUELIST) == 0,
		      "duelist sheet is sprites/duelist.png");
		check(std::strcmp(HeroSprite::sheetFor(HeroClass::CLERIC),
		                  Assets::Sprites::CLERIC) == 0,
		      "cleric sheet is sprites/cleric.png");

		{
			Probe<HeroSprite> hs;
			const Ref<MovieClip::Animation> anim = hs.currentAnim();
			check(hs.texture == Texture::get(Assets::Sprites::WARRIOR),
			      "HeroSprite picks the hero's own sheet");
			check(anim != nullptr && !anim->frames.empty(),
			      "HeroSprite plays an animation");
			if (anim != nullptr && !anim->frames.empty()) {
				checkNear(anim->frames[0].right * 256.0f, 12.0f,
				          "a hero frame is 12px wide");
				checkNear(anim->frames[0].bottom * 128.0f, 15.0f,
				          "a hero frame is 15px tall");
			}
		}

		// tiers(): the ROGUE sheet sliced into full-width 15px bands.
		const TextureFilm tiers = HeroSprite::tiers();
		check(tiers.texWidth() == 256, "tiers() uses the rogue sheet width");
		check(tiers.get(0) != nullptr && tiers.get(1) != nullptr,
		      "tier bands 0 and 1 exist");
		if (tiers.get(1) != nullptr) {
			checkNear(tiers.get(1)->top, 15.0f / 128.0f,
			          "tier 1 starts one frame down");
			checkNear(tiers.get(1)->height(), 15.0f / 128.0f,
			          "a tier band is one frame high");
		}

		// avatar(): the hero's sheet framed at (1,0,12,15) over the tier band.
		Ref<spd::game::com::watabou::noosa::Image> avatar =
		    HeroSprite::avatar(HeroClass::WARRIOR, 1);
		check(avatar != nullptr, "avatar() returns an image");
		check(avatar != nullptr &&
		          avatar->texture == Texture::get(Assets::Sprites::WARRIOR),
		      "avatar() uses the hero's sheet");
		if (avatar != nullptr) {
			checkNear(avatar->frame().top, 15.0f / 128.0f,
			          "avatar frame sits on tier 1's band");
			checkNear(avatar->frame().left, 1.0f / 256.0f,
			          "avatar frame starts one texel in");
			checkNear(avatar->frame().right, 12.0f / 256.0f,
			          "avatar frame is 11 texels wide");
		}

		Dungeon::setHeroCharProvider(nullptr);
		g_hero = nullptr;
		Dungeon::hero = nullptr;
		Dungeon::level = nullptr;
		(void)level;
	}

	// -------------------------------------------- 6: Mob::sprite mapping
	{
		Ref<Rat> rat = makeRef<Rat>();
		// The mob's Java class name is the identity the mapping follows.
		check(std::strcmp(rat->javaClassName(),
		                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat")
		          == 0,
		      "the Rat mob reports its Java class name");
		check(rat->spriteClass != nullptr &&
		          std::strcmp(rat->spriteClass,
		                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
		                      "RatSprite") == 0,
		      "the Rat mob names RatSprite as its sprite class");
		CharSprite* ratSprite = rat->sprite();
		check(ratSprite != nullptr, "Rat::sprite() returns a sprite");
		check(ratSprite != nullptr &&
		          ratSprite->texture == Texture::get(Assets::Sprites::RAT),
		      "the Rat mob maps to RatSprite (rat sheet)");
		check(rat->sprite() == ratSprite,
		      "the same mob returns the same sprite instance");

		Ref<Gnoll> gnoll = makeRef<Gnoll>();
		CharSprite* gnollSprite = gnoll->sprite();
		check(gnollSprite != nullptr, "Gnoll::sprite() returns a sprite");
		check(gnollSprite != nullptr &&
		          gnollSprite->texture == Texture::get(Assets::Sprites::GNOLL),
		      "the Gnoll mob maps to GnollSprite (gnoll sheet)");
		check(gnollSprite != ratSprite,
		      "different mobs get different sprite instances");

		// ArmoredBrute names ShieldedSprite: the mapping follows spriteClass,
		// not a one-to-one mob/sprite pairing.
		Ref<spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::
		        ArmoredBrute>
		    armored = makeRef<spd::game::com::shatteredpixel::shatteredpixeldungeon::
		                         actors::mobs::ArmoredBrute>();
		CharSprite* armoredSprite = armored->sprite();
		check(armoredSprite != nullptr,
		      "ArmoredBrute::sprite() returns a sprite");
		check(armoredSprite != nullptr &&
		          armoredSprite->texture == Texture::get(Assets::Sprites::BRUTE),
		      "ArmoredBrute maps to ShieldedSprite (brute sheet)");
	}

	// -------------------------------------------- 7: effects sheet lookups
	{
		Ref<spd::game::com::watabou::noosa::Image> banner =
		    BannerSprites::get(BannerSprites::Type::TITLE_PORT);
		check(banner != nullptr && banner->texture != nullptr,
		      "BannerSprites::get resolves interfaces/banners.png");
		if (banner != nullptr && banner->texture != nullptr) {
			checkNear(banner->frame().right, 139.0f / 480.0f,
			          "the title-port banner keeps Java's UV rect");
		}

		check(FloatingText::iconFilm() != nullptr,
		      "FloatingText resolves effects/text_icons.png");

		Speck speck;
		check(Speck::film() != nullptr,
		      "Speck resolves effects/specks.png");

		SpellSprite spell;
		spell.reset(SpellSprite::FOOD);
		check(spell.texture != nullptr,
		      "SpellSprite resolves effects/spell_icons.png");

		// The item sheets follow the same pipeline.
		sheetSizes()[Assets::Sprites::ITEMS] = {256, 512};
		sheetSizes()[Assets::Sprites::ITEM_ICONS] = {128, 128};
		spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
		    ItemSpriteSheet::initFromAssets();
		check(spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
		              ItemSpriteSheet::itemsTexture() != nullptr,
		      "ItemSpriteSheet resolves sprites/items.png");
		check(spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
		              ItemSpriteSheet::Icons::film != nullptr,
		      "ItemSpriteSheet resolves sprites/item_icons.png");
	}

	BitmapCache::setLoader(nullptr);
	BitmapCache::clear();
	Texture::clear();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave39_sprites: all %d checks passed\n", g_checks);
	return 0;
}
