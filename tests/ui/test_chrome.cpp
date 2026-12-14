// Tests for Chrome.
//
// WHAT THIS PINS
//  1. Every one of the 16 Chrome::Type values maps to a non-null NinePatch
//     with Chrome.java's exact margins (:47-83). The margins are the asset
//     contract even while the texture is procedural.
//  2. get() reuses one cached texture per Type.
//  3. Rendering: WINDOW, RED_BUTTON and GREY_BUTTON_TR stretched to 40x24
//     draw a border colour at the corners/edges and a different fill colour
//     in the centre -- i.e. the 9-slice really samples the generated bitmap.
//  4. resetCache() drops the cached textures and the next get() rebuilds
//     them, for every Type.

#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Chrome;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::NinePatch;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;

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

// Chrome.java margins, one row per Type, in enum order.
struct MarginCase {
	Chrome::Type type;
	int left;
	int top;
	int right;
	int bottom;
	const char* name;
};

const MarginCase kMargins[] = {
    {Chrome::Type::TOAST, 4, 4, 4, 4, "TOAST"},
    {Chrome::Type::TOAST_TR, 4, 4, 4, 4, "TOAST_TR"},
    {Chrome::Type::TOAST_TR_HEAVY, 4, 4, 4, 4, "TOAST_TR_HEAVY"},
    {Chrome::Type::TOAST_WHITE, 4, 4, 4, 4, "TOAST_WHITE"},
    {Chrome::Type::WINDOW, 6, 6, 6, 6, "WINDOW"},
    {Chrome::Type::WINDOW_SILVER, 7, 7, 7, 7, "WINDOW_SILVER"},
    {Chrome::Type::RED_BUTTON, 2, 2, 2, 2, "RED_BUTTON"},
    {Chrome::Type::GREY_BUTTON, 2, 2, 2, 2, "GREY_BUTTON"},
    {Chrome::Type::GREY_BUTTON_TR, 4, 4, 4, 4, "GREY_BUTTON_TR"},
    {Chrome::Type::TAG, 3, 3, 3, 3, "TAG"},
    {Chrome::Type::GEM, 13, 13, 13, 13, "GEM"},
    {Chrome::Type::SCROLL, 5, 11, 5, 11, "SCROLL"},
    {Chrome::Type::TAB_SET, 6, 6, 6, 6, "TAB_SET"},
    {Chrome::Type::TAB_SELECTED, 3, 7, 3, 5, "TAB_SELECTED"},
    {Chrome::Type::TAB_UNSELECTED, 3, 7, 3, 5, "TAB_UNSELECTED"},
    {Chrome::Type::BLANK, 0, 0, 0, 0, "BLANK"},
};

void checkMargins(const MarginCase& c) {
	auto patch = Chrome::get(c.type);
	check(patch != nullptr, c.name);
	if (patch == nullptr) return;
	checkEq(patch->marginLeft(), c.left, c.name);
	checkEq(patch->marginTop(), c.top, c.name);
	checkEq(patch->marginRight(), c.right, c.name);
	checkEq(patch->marginBottom(), c.bottom, c.name);
}

class ChromeScene : public Scene {
public:
	spd::Ref<NinePatch> window;
	spd::Ref<NinePatch> redButton;
	spd::Ref<NinePatch> greyButtonTr;

	void create() override {
		Scene::create();

		window = Chrome::get(Chrome::Type::WINDOW);
		window->size(40.0f, 24.0f);
		add(window);

		redButton = Chrome::get(Chrome::Type::RED_BUTTON);
		redButton->size(40.0f, 24.0f);
		redButton->y = 30.0f;
		add(redButton);

		greyButtonTr = Chrome::get(Chrome::Type::GREY_BUTTON_TR);
		greyButtonTr->size(40.0f, 24.0f);
		greyButtonTr->y = 60.0f;
		add(greyButtonTr);
	}
};

spd::Ref<ChromeScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<ChromeScene>();
	return g_scene;
}

uint16_t fbAt(int x, int y) {
	return hal_stub_fb()[y * HAL_DISPLAY_W + x];
}

// A 40x24 patch at `top`: the corners sample the border band, the middle
// samples the interior fill, and the background below is untouched.
void checkRenderedPatch(int top, const char* name) {
	char label[96];

	const uint16_t border = fbAt(1, top + 1);
	const uint16_t center = fbAt(20, top + 12);
	const uint16_t background = fbAt(1, top + 26);

	std::snprintf(label, sizeof(label), "%s border is drawn", name);
	check(border != background, label);
	std::snprintf(label, sizeof(label), "%s centre is drawn", name);
	check(center != background, label);
	std::snprintf(label, sizeof(label), "%s border and centre differ", name);
	check(border != center, label);

	// The whole margin band is one border colour, so all four corners agree.
	std::snprintf(label, sizeof(label), "%s corners share the border colour",
	              name);
	check(fbAt(38, top + 1) == border && fbAt(1, top + 22) == border &&
	          fbAt(38, top + 22) == border,
	      label);

	// The centre slice is fill, so neighbouring centre pixels agree too.
	std::snprintf(label, sizeof(label), "%s centre is uniform", name);
	check(fbAt(19, top + 11) == center && fbAt(21, top + 13) == center,
	      label);
}

}  // namespace

int main() {
	// ------------------------------------------------------------- margins
	const MarginCase* const end =
	    kMargins + sizeof(kMargins) / sizeof(kMargins[0]);
	checkEq(static_cast<int>(end - kMargins), 16,
	        "the table covers all 16 Type values");
	for (const MarginCase* c = kMargins; c != end; ++c) {
		checkMargins(*c);
	}

	// get() reuses the cached texture for one Type.
	{
		auto first = Chrome::get(Chrome::Type::WINDOW);
		auto second = Chrome::get(Chrome::Type::WINDOW);
		check(first->texture() == second->texture(),
		      "get() reuses the cached texture");
	}

	// ----------------------------------------------------------- rendering
	hal_stub_reset_display();
	hal_stub_reset_input();
	int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
	game.create();

	game.render();  // draw (nothing yet) then create the scene
	check(g_scene != nullptr, "scene created on the first frame");
	game.render();  // draw the three patches

	checkRenderedPatch(0, "WINDOW");
	checkRenderedPatch(30, "RED_BUTTON");
	checkRenderedPatch(60, "GREY_BUTTON_TR");

	game.destroy();

	// ---------------------------------------------------------- resetCache
	{
		auto before = Chrome::get(Chrome::Type::WINDOW);
		const spd::Ref<Texture> oldTexture = before->texture();
		Chrome::resetCache();
		auto after = Chrome::get(Chrome::Type::WINDOW);
		check(after != nullptr, "get() after resetCache");
		if (after != nullptr) {
			check(after->texture() != oldTexture,
			      "resetCache drops the cached texture");
			checkEq(after->marginLeft(), 6, "WINDOW margin after resetCache");
		}
	}
	// Every Type still resolves after the cache was cleared.
	for (const MarginCase* c = kMargins; c != end; ++c) {
		checkMargins(*c);
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("chrome: all %d checks passed\n", g_checks);
	return 0;
}
