// Tests for wave-39 lane B: UI/windows seam closures.
//
// WHAT THIS PINS
//  1. WndBag::Placeholder: Java's overrides and the nested-class instanceof
//     name used by InventoryPane's enable check.
//  2. WndBag::ItemSelector defaults (hideAfterSelecting true, preferredBag
//     null).
//  3. The sound ids migrated in ui/windows: every named Assets::Sounds path is
//     in the bank, the bank count is 67 and unknown paths map to -1.
//  3b. The UI atlases resolve through Texture::get with Java's sheet
//     dimensions (real asset when staged, placeholder otherwise), and unknown
//     asset names resolve to null.
//  4. WndTextInput: the landscape width branch, the text box's initial value
//     and max length, the copy/paste enable state, and the enter path passing
//     the text to onSelect() before hiding.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/TextInput.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Sample.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Item;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
    ItemSpriteSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::BuffIcon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::IconButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Icons;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndBag;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndOptions;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::
    WndTextInput;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Sample;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::TextInput;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const std::string& got, const std::string& want,
              const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

// WndBag.ItemSelector probe: only the pure virtuals are implemented.
class ProbeSelector : public WndBag::ItemSelector {
public:
	std::string textPrompt() override { return "pick"; }
	bool itemSelectable(spd::Ref<Item>) override { return true; }
	void onSelect(spd::Ref<Item>) override {}
};

// WndOptions with an info row on option 0, to pin the shrunk button + INFO
// IconButton layout.
class InfoOptions : public WndOptions {
public:
	InfoOptions() : WndOptions("T", "M", {"A", "B"}) {
		// C++ does not dispatch to hasInfo() from the base constructor, so
		// the body is laid out again with the override active (the
		// WndOptionsCondensed pattern documented in WndOptions.h).
		clearBody();
		layoutBody(bodyPos_, "M", {"A", "B"});
	}

	bool hasInfo(int index) override { return index == 0; }
	void onInfo(int index) override { infoIndex = index; }

	int infoIndex = -1;
};

// Exposes WndTextInput's protected children and records onSelect/hide.
class TestWndTextInput : public WndTextInput {
public:
	TestWndTextInput(const std::string& title, const std::string& body,
	                 const std::string& initialValue, int maxLength,
	                 bool multiLine)
	    : WndTextInput(title, body, initialValue, maxLength, multiLine, "ok",
	                   "cancel") {}

	void onSelect(bool positive, const std::string& text) override {
		selectedPositive = positive;
		selectedText = text;
		++selectedCount;
	}

	// A no-op hide: the real one destroys the children running the callback.
	void hide() override { hidden = true; }

	TextInput* box() { return textBox.get(); }
	RedButton* copyBtn() { return btnCopy.get(); }
	RedButton* pasteBtn() { return btnPaste.get(); }

	bool hidden = false;
	bool selectedPositive = false;
	int selectedCount = 0;
	std::string selectedText;
};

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
	game.render();

	// ------------------------------------------- 1: WndBag::Placeholder
	{
		auto placeholder = spd::makeRef<WndBag::Placeholder>(
		    ItemSpriteSheet::WEAPON_HOLDER);

		check(placeholder->image() == ItemSpriteSheet::WEAPON_HOLDER,
		      "placeholder keeps the holder image id");
		checkStr(placeholder->name().str(), "", "placeholder has no name");
		check(placeholder->isIdentified(),
		      "placeholder is always identified");
		check(placeholder->isEquipped(nullptr),
		      "placeholder is always equipped");
		check(placeholder->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.windows."
		          "WndBag$Placeholder"),
		      "placeholder answers its nested JVM name");
		check(placeholder->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.Item"),
		      "placeholder still is an Item");
		check(!placeholder->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "Potion"),
		      "placeholder is not a Potion");
	}

	// ---------------------------------------- 2: ItemSelector defaults
	{
		ProbeSelector selector;
		checkStr(selector.textPrompt(), "pick", "selector keeps its prompt");
		check(selector.hideAfterSelecting(),
		      "selector hides after selecting by default");
		check(selector.preferredBag() == nullptr,
		      "selector has no preferred bag by default");
	}

	// -------------------------------------------- 3: migrated sound ids
	{
		int count = 0;
		const char* const* all = Assets::Sounds::all(&count);
		check(count == 67, "the sound bank has Java's 67 entries");
		check(all != nullptr, "the sound bank table is present");

		const char* const migrated[] = {
		    Assets::Sounds::CLICK, Assets::Sounds::LEVELUP,
		    Assets::Sounds::EVOKE, Assets::Sounds::MIMIC,
		    Assets::Sounds::GOLD,  Assets::Sounds::HIT,
		    Assets::Sounds::ITEM,  Assets::Sounds::SHATTER,
		    Assets::Sounds::SECRET};
		for (const char* sound : migrated) {
			check(Sample::idFor(sound) >= 0, "migrated sound is in the bank");
		}
		check(Sample::idFor(Assets::Sounds::CLICK) !=
		          Sample::idFor(Assets::Sounds::LEVELUP),
		      "distinct sounds have distinct ids");
		check(Sample::idFor("sounds/not_a_sound.mp3") == -1,
		      "unknown sound paths map to -1");
		check(Sample::idFor(nullptr) == -1, "null sound paths map to -1");
	}

	// -------------------------------------- 3b: UI atlas texture lookup
	{
		// Icons frames interfaces/icons.png (256x128 in Java), whether the
		// real staged sheet loaded or the placeholder stands in.
		auto icon = spd::game::com::shatteredpixel::shatteredpixeldungeon::
		    ui::get(Icons::ENTER);
		check(icon != nullptr, "Icons builds an image");
		if (icon != nullptr && icon->texture != nullptr) {
			checkEq(icon->texture->width(), 256, "icons atlas width");
			checkEq(icon->texture->height(), 128, "icons atlas height");

			// When the staging tree is available the atlas IS the cached
			// Texture::get result (same shared object, same cache key).
			auto cached = Texture::get(Assets::Interfaces::ICONS);
			if (cached != nullptr) {
				check(cached == icon->texture,
				      "Icons uses the cached real icons atlas");
			}
		}

		// BuffIcon slices the two buff sheets (128x64 and 256x128).
		BuffIcon small(0, false);
		check(small.texture != nullptr, "small buff icon has a texture");
		if (small.texture != nullptr) {
			checkEq(small.texture->width(), 128, "small buff atlas width");
			checkEq(small.texture->height(), 64, "small buff atlas height");
		}
		BuffIcon large(0, true);
		check(large.texture != nullptr, "large buff icon has a texture");
		if (large.texture != nullptr) {
			checkEq(large.texture->width(), 256, "large buff atlas width");
			checkEq(large.texture->height(), 128, "large buff atlas height");
		}

		// Texture::get caches per asset name and rejects unknown names.
		if (Texture::get(Assets::Interfaces::TOOLBAR) != nullptr) {
			check(Texture::get(Assets::Interfaces::TOOLBAR) ==
			          Texture::get(Assets::Interfaces::TOOLBAR),
			      "Texture::get caches by asset name");
			checkEq(Texture::get(Assets::Interfaces::TOOLBAR)->width(), 256,
			        "toolbar atlas width");
			checkEq(Texture::get(Assets::Interfaces::TOOLBAR)->height(), 32,
			        "toolbar atlas height");
		}
		check(Texture::get("interfaces/not_a_real_atlas.png") == nullptr,
		      "unknown asset names resolve to null");
	}

	// ------------------------------------------- 4: WndOptions info row
	{
		auto wnd = spd::makeRef<InfoOptions>();
		// Children: blocker, shadow, chrome, title, message, btn0, info0,
		// btn1 (the prefix the existing WndOptions test pins).
		auto btn0 = std::static_pointer_cast<RedButton>(wnd->get(5));
		auto info0 = std::static_pointer_cast<IconButton>(wnd->get(6));
		check(btn0 != nullptr, "option 0 is a RedButton");
		check(info0 != nullptr, "option 0 gets an INFO IconButton");
		if (btn0 != nullptr) {
			checkNear(btn0->width(), 144.0f - 18.0f,
			          "the option button shrinks by BUTTON_HEIGHT");
		}
		if (info0 != nullptr) {
			checkNear(info0->width(), 18.0f,
			          "the INFO button is BUTTON_HEIGHT wide");
		}
		auto btn1 = std::static_pointer_cast<RedButton>(wnd->get(7));
		check(btn1 != nullptr, "option 1 follows the info row");
		if (btn1 != nullptr) {
			checkNear(btn1->width(), 144.0f,
			          "an option without info keeps the full width");
		}
		wnd->hide();
	}

	// --------------------------------------------- 5: WndTextInput
	{
		// Landscape: a body or multiline input widens the window.
		TestWndTextInput narrow("Title", "", "", 50, false);
		checkNear(narrow.width(), 135.0f, "portrait width without body");

		TestWndTextInput wide("Title", "Body", "", 50, false);
		checkNear(wide.width(), 220.0f, "landscape extra width with body");

		TestWndTextInput wideMulti("Title", "", "", 50, true);
		checkNear(wideMulti.width(), 220.0f,
		          "landscape extra width when multiline");

		// The text box is real and got Java's rect.
		check(narrow.box() != nullptr, "the text box exists");
		if (narrow.box() != nullptr) {
			checkNear(narrow.box()->left(), 1.0f, "text box x is MARGIN");
			checkNear(narrow.box()->width(), 135.0f - 3.0f - 16.0f,
			          "text box width is width-3*MARGIN-BUTTON_HEIGHT");
			checkNear(narrow.box()->height(), 16.0f,
			          "single-line input is 16 px tall");
		}

		// Initial value and max length.
		TestWndTextInput input("Title", "", "hello", 5, false);
		checkStr(input.box()->getText(), "hello",
		         "initial value is set on the box");
		input.box()->insertText("world");
		checkStr(input.box()->getText(), "hello",
		         "maxLength blocks text past the limit");

		// Copy enable tracks the text.
		check(input.copyBtn()->active, "copy is enabled for non-empty text");
		input.box()->selectAll();
		input.box()->backspace();
		checkStr(input.box()->getText(), "", "select-all + backspace clears");
		check(!input.copyBtn()->active, "copy is disabled for empty text");

		// Paste enable tracks the clipboard.
		check(!input.pasteBtn()->active, "paste is disabled for empty clipboard");
		TextInput::clipboard() = "hello";
		input.box()->onClipBoardUpdate();
		check(input.pasteBtn()->active,
		      "paste is enabled when the clipboard has contents");
		input.box()->pasteFromClipboard();
		checkStr(input.box()->getText(), "hello", "paste inserts the clipboard");

		// Copy writes the clipboard.
		TextInput::clipboard().clear();
		input.box()->copyToClipboard();
		checkStr(TextInput::clipboard(), "hello",
		         "copy writes the text to the clipboard");

		// Enter passes the text to onSelect(), then hides.
		input.box()->enterPressed();
		check(input.selectedCount == 1, "enter calls onSelect once");
		check(input.selectedPositive, "enter is the positive action");
		checkStr(input.selectedText, "hello", "enter passes the box text");
		check(input.hidden, "enter hides the window afterwards");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("%d checks passed\n", g_checks);
	return 0;
}
