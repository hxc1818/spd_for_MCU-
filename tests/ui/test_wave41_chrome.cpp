// Tests for Wave 41 lane A: real Chrome nine-patch + painter trap pass.
//
// WHAT THIS PINS
//  1. FALLBACK: with no asset loader installed (headless), every Chrome::Type
//     still resolves to a NinePatch with Chrome.java's exact margins and a
//     procedural texture at least marginHor+4 x marginVer+4, cached per Type
//     and dropped by resetCache().
//  2. ATLAS: with a fake 128x64 interfaces/chrome.png installed through
//     BitmapCache's loader seam, every Type slices the shared atlas at
//     Chrome.java's exact source rectangle (pinned through
//     NinePatch::sourceRect()) with its exact margins and slice size. Types
//     that share a Java slice (TOAST_TR / GREY_BUTTON_TR) share it here too.
//  3. TRAP PASS: RegularPainter::paintTraps places the configured number of
//     traps (clamped to one per five valid cells), installs them through
//     Level::setTrap and sets TRAP/SECRET_TRAP to match each trap's
//     visibility; a TRAPS-feeling floor paints five times the traps with the
//     extras revealed.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ChillingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WornDartTrap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace traps = levels::traps;
namespace noosa = spd::game::com::watabou::noosa;
namespace watabou = spd::game::com::watabou;

using spdn::Chrome;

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

void checkEqf(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// One row of Chrome.java :47-83, in enum order: the chrome.png source
// rectangle and the 9-patch margins.
struct Row {
	Chrome::Type type;
	int x;
	int y;
	int w;
	int h;
	int left;
	int top;
	int right;
	int bottom;
	const char* name;
};

const Row kRows[] = {
    {Chrome::Type::TOAST, 20, 0, 9, 9, 4, 4, 4, 4, "TOAST"},
    {Chrome::Type::TOAST_TR, 20, 9, 9, 9, 4, 4, 4, 4, "TOAST_TR"},
    {Chrome::Type::TOAST_TR_HEAVY, 29, 9, 9, 9, 4, 4, 4, 4, "TOAST_TR_HEAVY"},
    {Chrome::Type::TOAST_WHITE, 29, 0, 9, 9, 4, 4, 4, 4, "TOAST_WHITE"},
    {Chrome::Type::WINDOW, 0, 0, 20, 20, 6, 6, 6, 6, "WINDOW"},
    {Chrome::Type::WINDOW_SILVER, 86, 0, 22, 22, 7, 7, 7, 7, "WINDOW_SILVER"},
    {Chrome::Type::RED_BUTTON, 38, 0, 6, 6, 2, 2, 2, 2, "RED_BUTTON"},
    {Chrome::Type::GREY_BUTTON, 38, 6, 6, 6, 2, 2, 2, 2, "GREY_BUTTON"},
    {Chrome::Type::GREY_BUTTON_TR, 20, 9, 9, 9, 4, 4, 4, 4,
     "GREY_BUTTON_TR"},
    {Chrome::Type::TAG, 22, 18, 16, 14, 3, 3, 3, 3, "TAG"},
    {Chrome::Type::GEM, 0, 32, 32, 32, 13, 13, 13, 13, "GEM"},
    {Chrome::Type::SCROLL, 32, 32, 32, 32, 5, 11, 5, 11, "SCROLL"},
    {Chrome::Type::TAB_SET, 64, 0, 20, 20, 6, 6, 6, 6, "TAB_SET"},
    {Chrome::Type::TAB_SELECTED, 65, 22, 8, 13, 3, 7, 3, 5, "TAB_SELECTED"},
    {Chrome::Type::TAB_UNSELECTED, 75, 22, 8, 13, 3, 7, 3, 5,
     "TAB_UNSELECTED"},
    {Chrome::Type::BLANK, 45, 0, 1, 1, 0, 0, 0, 0, "BLANK"},
};

constexpr int kRowCount = static_cast<int>(sizeof(kRows) / sizeof(kRows[0]));

void checkMargins(const Row& r) {
	const spd::Ref<noosa::NinePatch> patch = Chrome::get(r.type);
	check(patch != nullptr, r.name);
	if (patch == nullptr) return;
	checkEq(patch->marginLeft(), r.left, r.name);
	checkEq(patch->marginTop(), r.top, r.name);
	checkEq(patch->marginRight(), r.right, r.name);
	checkEq(patch->marginBottom(), r.bottom, r.name);
}

// ---------------------------------------------------------------------------
// The fake interfaces/chrome.png asset
// ---------------------------------------------------------------------------

std::shared_ptr<noosa::Bitmap>& chromeAtlasSlot() {
	static std::shared_ptr<noosa::Bitmap> atlas;
	return atlas;
}

// A 128x64 stand-in for the real sheet: every pixel encodes its coordinate,
// so a wrong source rectangle would sample visibly different data.
std::shared_ptr<noosa::Bitmap> chromeAtlas() {
	std::shared_ptr<noosa::Bitmap>& atlas = chromeAtlasSlot();
	if (atlas == nullptr) {
		atlas = std::make_shared<noosa::Bitmap>(128, 64);
		for (int y = 0; y < 64; y++) {
			for (int x = 0; x < 128; x++) {
				atlas->set(x, y, 0xFF000000u |
				                     (static_cast<uint32_t>(x) << 8) |
				                     static_cast<uint32_t>(y));
			}
		}
	}
	return atlas;
}

std::shared_ptr<noosa::Bitmap> chromeLoader(const std::string& assetName) {
	if (assetName != spdn::Assets::Interfaces::CHROME) return nullptr;
	return chromeAtlas();
}

// ---------------------------------------------------------------------------
// 1. Headless fallback
// ---------------------------------------------------------------------------

void testFallback() {
	watabou::utils::BitmapCache::setLoader(nullptr);
	Chrome::resetCache();

	for (int i = 0; i < kRowCount; i++) {
		const Row& r = kRows[i];
		checkMargins(r);

		const spd::Ref<noosa::NinePatch> patch = Chrome::get(r.type);
		if (patch == nullptr) continue;
		checkEq(static_cast<int>(patch->width),
		        r.left + r.right + 4, r.name);
		checkEq(static_cast<int>(patch->height),
		        r.top + r.bottom + 4, r.name);
	}

	// The fallback texture is cached per Type...
	const spd::Ref<noosa::NinePatch> window = Chrome::get(Chrome::Type::WINDOW);
	const spd::Ref<noosa::NinePatch> toast = Chrome::get(Chrome::Type::TOAST);
	check(window->texture() != toast->texture(),
	      "fallback textures are per Type");
	check(window->texture() == Chrome::get(Chrome::Type::WINDOW)->texture(),
	      "fallback texture is cached");

	// ...and resetCache() drops it.
	const spd::Ref<noosa::Texture> oldTexture = window->texture();
	Chrome::resetCache();
	check(Chrome::get(Chrome::Type::WINDOW)->texture() != oldTexture,
	      "resetCache drops the fallback texture");
}

// ---------------------------------------------------------------------------
// 2. Real atlas slicing
// ---------------------------------------------------------------------------

void testAtlas() {
	watabou::utils::BitmapCache::setLoader(&chromeLoader);
	noosa::Texture::clear();
	Chrome::resetCache();

	const spd::Ref<noosa::Texture> atlas =
	    noosa::Texture::get(spdn::Assets::Interfaces::CHROME);
	check(atlas != nullptr, "the fake chrome.png loads through Texture::get");
	if (atlas == nullptr) return;

	for (int i = 0; i < kRowCount; i++) {
		const Row& r = kRows[i];
		checkMargins(r);

		const spd::Ref<noosa::NinePatch> patch = Chrome::get(r.type);
		if (patch == nullptr) continue;

		check(patch->texture() == atlas, r.name);
		checkEq(static_cast<int>(patch->width), r.w, r.name);
		checkEq(static_cast<int>(patch->height), r.h, r.name);

		// The exact source region, as normalised UVs: same computation
		// NinePatch's constructor performs from (x, y, w, h).
		float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
		atlas->uvRect(r.x, r.y, r.x + r.w, r.y + r.h, u0, v0, u1, v1);
		checkEqf(patch->sourceRect().left, u0, r.name);
		checkEqf(patch->sourceRect().top, v0, r.name);
		checkEqf(patch->sourceRect().right, u1, r.name);
		checkEqf(patch->sourceRect().bottom, v1, r.name);
	}

	// Java shares one slice between TOAST_TR and GREY_BUTTON_TR; the distinct
	// styles must not share.
	check(Chrome::get(Chrome::Type::TOAST_TR)->sourceRect().left ==
	          Chrome::get(Chrome::Type::GREY_BUTTON_TR)->sourceRect().left &&
	      Chrome::get(Chrome::Type::TOAST_TR)->sourceRect().top ==
	          Chrome::get(Chrome::Type::GREY_BUTTON_TR)->sourceRect().top,
	      "TOAST_TR and GREY_BUTTON_TR share Java's slice");
	check(Chrome::get(Chrome::Type::WINDOW)->sourceRect().left !=
	          Chrome::get(Chrome::Type::TAB_SET)->sourceRect().left,
	      "WINDOW and TAB_SET are different slices");

	// BLANK is Java's 1x1 zero-margin patch.
	const spd::Ref<noosa::NinePatch> blank = Chrome::get(Chrome::Type::BLANK);
	checkEq(static_cast<int>(blank->width), 1, "BLANK width");
	checkEq(static_cast<int>(blank->height), 1, "BLANK height");
	checkEq(blank->marginHor(), 0, "BLANK marginHor");
	checkEq(blank->marginVer(), 0, "BLANK marginVer");
}

// ---------------------------------------------------------------------------
// 3. The painter trap pass
// ---------------------------------------------------------------------------

// The smallest concrete Level (Level itself is abstract).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override { return kName; }

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}

	static constexpr const char* kName =
		"com.shatteredpixel.shatteredpixeldungeon.levels."
		"TestWave41ChromeLevel";
};

// RegularPainter's decoration pass is abstract; the trap pass is what the
// test drives, so an empty decorate() is enough.
class TestPainter : public levels::painters::RegularPainter {
protected:
	void decorate(levels::Level& level,
	              spd::ArrayList<rooms::Room*>& roomList) override {
		(void)level;
		(void)roomList;
	}
};

// A walled w x h floor with an open interior, like a real level: the trap pass
// reads neighbours of each EMPTY cell, so the border must be WALL.
spd::Ref<TestLevel> openLevel(int w, int h) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			const bool border = x == 0 || y == 0 || x == w - 1 || y == h - 1;
			level->map[static_cast<size_t>(y * w + x)] =
			    border ? levels::Terrain::WALL : levels::Terrain::EMPTY;
		}
	}
	return level;
}

// Open interior cells (the trap pass's valid-cell pool).
int interiorCells(int w, int h) {
	return (w - 2) * (h - 2);
}

// One paint pass on a seeded generator, like RegularLevel::build() runs it.
void paintFloor(TestPainter& painter, levels::Level& level) {
	watabou::utils::Random::resetGenerators();
	watabou::utils::Random::pushGenerator(0x41A);
	check(painter.paint(level), "the paint pass succeeds");
	watabou::utils::Random::popGenerator();
}

void checkTrapCells(const levels::Level& level, const char* expectedClass) {
	const std::vector<int> cells = level.traps.keyArray();
	checkEq(static_cast<long long>(cells.size()),
	        static_cast<long long>(level.traps.size), "one key per trap");
	for (const int cell : cells) {
		const spd::Ref<traps::Trap> trap = level.traps.get(cell);
		check(trap != nullptr, "trap entry is non-null");
		if (trap == nullptr) continue;
		checkEq(trap->pos, cell, "trap key matches its pos");
		const int32_t tile = level.map[static_cast<size_t>(cell)];
		check(tile == levels::Terrain::TRAP ||
		          tile == levels::Terrain::SECRET_TRAP,
		      "trap cell holds a trap tile");
		check((tile == levels::Terrain::TRAP) == trap->visible,
		      "trap tile matches the trap's visibility");
		check(std::strcmp(trap->javaClassName(), expectedClass) == 0,
		      "the painted trap is the configured class");
	}
}

int visibleTraps(const levels::Level& level) {
	int visible = 0;
	for (const spd::Ref<traps::Trap>& trap : level.traps.valueList()) {
		if (trap->visible) visible++;
	}
	return visible;
}

void testTrapPass() {
	// Keep the trap TUs (and their registry initializers) linked, then use the
	// registry entries exactly as a level's trapClasses() does.
	const spd::Ref<traps::WornDartTrap> linkedDart =
	    spd::makeRef<traps::WornDartTrap>();
	const spd::Ref<traps::ChillingTrap> linkedChilling =
	    spd::makeRef<traps::ChillingTrap>();
	(void)linkedDart;
	(void)linkedChilling;
	const spd::Class* const dartCls = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		"WornDartTrap");
	const spd::Class* const chillingCls = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		"ChillingTrap");
	check(dartCls != nullptr, "WornDartTrap is registered");
	check(chillingCls != nullptr, "ChillingTrap is registered");
	if (dartCls == nullptr || chillingCls == nullptr) return;

	// No hero means no TrapMechanism trinket.
	spdn::Dungeon::hero = nullptr;

	// 9x9 walled floor: 49 valid cells -> the clamp allows 9 traps.
	// WornDartTrap cannot be hidden, so every placed trap is revealed.
	{
		TestPainter painter;
		painter.setTraps(3, {dartCls}, {1.0f});
		const spd::Ref<TestLevel> level = openLevel(9, 9);
		paintFloor(painter, *level);
		checkEq(level->traps.size, 3, "three traps are painted");
		checkTrapCells(
		    *level,
		    "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		    "WornDartTrap");
		checkEq(visibleTraps(*level), 3,
		        "WornDartTrap cannot be hidden, so all are visible");
	}

	// The one-trap-per-five-cells clamp.
	{
		TestPainter painter;
		painter.setTraps(100, {dartCls}, {1.0f});
		const spd::Ref<TestLevel> level = openLevel(9, 9);
		paintFloor(painter, *level);
		checkEq(level->traps.size, interiorCells(9, 9) / 5,
		        "nTraps clamps to validCells/5");
		checkTrapCells(
		    *level,
		    "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		    "WornDartTrap");
	}

	// A hideable trap with no hero stays hidden (SECRET_TRAP).
	{
		TestPainter painter;
		painter.setTraps(2, {chillingCls}, {1.0f});
		const spd::Ref<TestLevel> level = openLevel(9, 9);
		paintFloor(painter, *level);
		checkEq(level->traps.size, 2, "two ChillingTrap are painted");
		checkTrapCells(
		    *level,
		    "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		    "ChillingTrap");
		checkEq(visibleTraps(*level), 0, "a hideable trap stays hidden");
		for (const int cell : level->traps.keyArray()) {
			checkEq(level->map[static_cast<size_t>(cell)],
			        levels::Terrain::SECRET_TRAP,
			        "a hidden trap is a SECRET_TRAP");
		}
	}

	// A traps-feeling floor paints 5x the traps; the extras are all revealed.
	{
		TestPainter painter;
		painter.setTraps(2, {chillingCls}, {1.0f});
		const spd::Ref<TestLevel> level = openLevel(15, 15);
		level->feeling = levels::Level::Feeling::TRAPS;
		paintFloor(painter, *level);
		checkEq(level->traps.size, 10, "a traps feeling paints 5x the traps");
		checkTrapCells(
		    *level,
		    "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		    "ChillingTrap");
		checkEq(visibleTraps(*level), 8,
		        "the extra traps on a traps feeling are revealed");
	}
}

}  // namespace

int main() {
	testFallback();
	testAtlas();
	testTrapPass();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave41 chrome: all %d checks passed\n", g_checks);
	return 0;
}
