// Tests for the SPD ui-core wave 35 batch: Icons.
//
// WHAT THIS PINS
//  1. The enum keeps Java's declaration order: ENTER is 0, ALASTAIR is 92, and
//     every constant between them has a stable index (spot-checked).
//  2. Every frame is Java's uvRectBySize rectangle on the real 256x128
//     interfaces/icons.png geometry (the pixels are a placeholder, the UVs are
//     exact): ENTER, GOLD, CLOSE, SKULL, BUSY, COMPASS, DEPTH, BACKPACK,
//     POTION_BANDOLIER and the scaled-down CELESTI logo.
//  3. DISPLAY branches exactly like Java: landscape -> DISPLAY_LAND, portrait
//     -> DISPLAY_PORT.
//  4. The run-type offsets move the depth icons by (64, 8) for daily/replay and
//     custom-seed runs.
//  5. get(HeroClass) returns the matching ItemSprite frame for all six classes,
//     with the mage staff's 2-pixel top chop.
//  6. get(Feeling)/getLarge(Feeling) map every feeling to the matching icon.
//
// The atlas pixels are a placeholder, so this never compares colours: it
// compares the normalised frame rectangles and the enum identity.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Icons;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::get;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::getLarge;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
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

// Java: icon.texture.uvRectBySize( x, y, w, h ).
RectF uvRectBySize(const Image& icon, int x, int y, int w, int h) {
	float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
	icon.texture->uvRect(x, y, x + w, y + h, u0, v0, u1, v1);
	return RectF(u0, v0, u1, v1);
}

void expectFrame(Icons type, int x, int y, int w, int h, const char* what) {
	const spd::Ref<Image> icon = get(type);
	check(icon != nullptr, what);
	if (icon != nullptr) {
		check(sameRect(icon->frame(), uvRectBySize(*icon, x, y, w, h)), what);
	}
}

}  // namespace

int main() {
	Game::width = 480;
	Game::height = 320;
	PixelScene::defaultZoom = 1.0f;
	Dungeon::daily = false;
	Dungeon::dailyReplay = false;
	Dungeon::customSeedText = spd::String("");

	// ------------------------------------------- 1: enum order
	check(static_cast<int>(Icons::ENTER) == 0, "ENTER is index 0");
	check(static_cast<int>(Icons::JOURNAL) == 8, "JOURNAL is index 8");
	check(static_cast<int>(Icons::EXIT) == 9, "EXIT is index 9");
	check(static_cast<int>(Icons::SHUFFLE) == 26, "SHUFFLE is index 26");
	check(static_cast<int>(Icons::TARGET) == 27, "TARGET is index 27");
	check(static_cast<int>(Icons::PASTE) == 39, "PASTE is index 39");
	check(static_cast<int>(Icons::GRASS) == 47, "GRASS is index 47");
	check(static_cast<int>(Icons::DISTANT_WELL) == 59, "DISTANT_WELL is 59");
	check(static_cast<int>(Icons::SKULL) == 60, "SKULL is index 60");
	check(static_cast<int>(Icons::POTION_BANDOLIER) == 82,
	      "POTION_BANDOLIER is 82");
	check(static_cast<int>(Icons::LIBGDX) == 83, "LIBGDX is index 83");
	check(static_cast<int>(Icons::ALASTAIR) == 92, "ALASTAIR is index 92");

	// ------------------------------------------- 2: exact frame rectangles
	expectFrame(Icons::ENTER, 0, 0, 16, 16, "ENTER frame");
	expectFrame(Icons::GOLD, 17, 0, 17, 16, "GOLD frame");
	expectFrame(Icons::CLOSE, 80, 32, 11, 11, "CLOSE frame");
	expectFrame(Icons::SKULL, 0, 80, 8, 8, "SKULL frame");
	expectFrame(Icons::BUSY, 8, 80, 8, 8, "BUSY frame");
	expectFrame(Icons::COMPASS, 0, 88, 7, 5, "COMPASS frame");
	expectFrame(Icons::DEPTH, 32, 80, 6, 7, "DEPTH frame");
	expectFrame(Icons::BACKPACK, 176, 80, 10, 10, "BACKPACK frame");
	expectFrame(Icons::POTION_BANDOLIER, 216, 80, 10, 10,
	            "POTION_BANDOLIER frame");
	expectFrame(Icons::STAIRS, 0, 64, 15, 16, "STAIRS frame");

	// The large about-screen logos are scaled down by align(0.49f).
	{
		const spd::Ref<Image> celesti = get(Icons::CELESTI);
		check(sameRect(celesti->frame(), uvRectBySize(*celesti, 32, 96, 32, 32)),
		      "CELESTI frame");
		check(near(celesti->scale.x, PixelScene::align(0.49f)) &&
		          near(celesti->scale.y, PixelScene::align(0.49f)),
		      "CELESTI is scaled by align(0.49f)");
	}

	// ------------------------------------------- 3: DISPLAY orientation
	{
		Game::width = 480;
		Game::height = 320;
		const spd::Ref<Image> land = get(Icons::DISPLAY);
		const spd::Ref<Image> wantLand = get(Icons::DISPLAY_LAND);
		check(PixelScene::landscape(), "landscape() with 480x320");
		check(sameRect(land->frame(), wantLand->frame()),
		      "DISPLAY -> DISPLAY_LAND when landscape");

		Game::width = 320;
		Game::height = 480;
		const spd::Ref<Image> port = get(Icons::DISPLAY);
		const spd::Ref<Image> wantPort = get(Icons::DISPLAY_PORT);
		check(!PixelScene::landscape(), "portrait() with 320x480");
		check(sameRect(port->frame(), wantPort->frame()),
		      "DISPLAY -> DISPLAY_PORT when portrait");

		Game::width = 480;
		Game::height = 320;
	}

	// ------------------------------------------- 4: run-type offsets
	{
		const spd::Ref<Image> normal = get(Icons::DEPTH);

		Dungeon::daily = true;
		const spd::Ref<Image> daily = get(Icons::DEPTH);
		check(sameRect(daily->frame(), uvRectBySize(*daily, 32 + 64, 80, 6, 7)),
		      "daily shifts DEPTH by x=64");

		Dungeon::dailyReplay = true;
		const spd::Ref<Image> replay = get(Icons::DEPTH);
		check(sameRect(replay->frame(),
		               uvRectBySize(*replay, 32 + 64, 80 + 8, 6, 7)),
		      "daily replay shifts DEPTH by y=8");

		Dungeon::daily = false;
		Dungeon::dailyReplay = false;
		Dungeon::customSeedText = spd::String("ABCDEF");
		const spd::Ref<Image> seeded = get(Icons::DEPTH);
		check(sameRect(seeded->frame(), uvRectBySize(*seeded, 32, 80 + 8, 6, 7)),
		      "custom seed shifts DEPTH by y=8");

		Dungeon::customSeedText = spd::String("");
		const spd::Ref<Image> back = get(Icons::DEPTH);
		check(sameRect(back->frame(), normal->frame()),
		      "no run type -> the plain DEPTH frame");
	}

	// ------------------------------------------- 5: HeroClass overload
	{
		struct Case {
			HeroClass cl;
			int image;
		};
		const Case cases[] = {
		    {HeroClass::WARRIOR, ItemSpriteSheet::SEAL},
		    {HeroClass::ROGUE, ItemSpriteSheet::ARTIFACT_CLOAK},
		    {HeroClass::HUNTRESS, ItemSpriteSheet::SPIRIT_BOW},
		    {HeroClass::DUELIST, ItemSpriteSheet::RAPIER},
		    {HeroClass::CLERIC, ItemSpriteSheet::ARTIFACT_TOME},
		};
		for (const Case& c : cases) {
			const spd::Ref<Image> got = get(c.cl);
			ItemSprite want(c.image);
			check(got != nullptr && sameRect(got->frame(), want.frame()),
			      "HeroClass icon matches its ItemSprite");
		}

		// MAGE chops frame.height()/8 off the top of the staff sprite.
		const spd::Ref<Image> mage = get(HeroClass::MAGE);
		ItemSprite staff(ItemSpriteSheet::MAGES_STAFF);
		RectF want = staff.frame();
		want.top += want.height() / 8.0f;
		check(mage != nullptr && sameRect(mage->frame(), want),
		      "MAGE staff frame is chopped by height/8");
	}

	// ------------------------------------------- 6: Feeling overloads
	{
		struct Case {
			Level::Feeling feeling;
			Icons small;
			Icons large;
		};
		const Case cases[] = {
		    {Level::Feeling::NONE, Icons::DEPTH, Icons::STAIRS},
		    {Level::Feeling::CHASM, Icons::DEPTH_CHASM, Icons::STAIRS_CHASM},
		    {Level::Feeling::WATER, Icons::DEPTH_WATER, Icons::STAIRS_WATER},
		    {Level::Feeling::GRASS, Icons::DEPTH_GRASS, Icons::STAIRS_GRASS},
		    {Level::Feeling::DARK, Icons::DEPTH_DARK, Icons::STAIRS_DARK},
		    {Level::Feeling::LARGE, Icons::DEPTH_LARGE, Icons::STAIRS_LARGE},
		    {Level::Feeling::TRAPS, Icons::DEPTH_TRAPS, Icons::STAIRS_TRAPS},
		    {Level::Feeling::SECRETS, Icons::DEPTH_SECRETS,
		     Icons::STAIRS_SECRETS},
		};
		for (const Case& c : cases) {
			const spd::Ref<Image> small = get(c.feeling);
			const spd::Ref<Image> smallWant = get(c.small);
			check(small != nullptr &&
			          sameRect(small->frame(), smallWant->frame()),
			      "Feeling -> depth icon");

			const spd::Ref<Image> large = getLarge(c.feeling);
			const spd::Ref<Image> largeWant = get(c.large);
			check(large != nullptr &&
			          sameRect(large->frame(), largeWant->frame()),
			      "Feeling -> stairs icon");
		}
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35_ui_core: all %d checks passed\n", g_checks);
	return 0;
}
