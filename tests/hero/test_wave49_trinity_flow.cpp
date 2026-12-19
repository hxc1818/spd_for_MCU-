// SPD-MCU -- Wave 49 lane C: the Trinity use flow end-to-end.
//
// WHAT THIS PINS
//  1. Trinity::activate: no imbued form logs Java's no_imbue warning and shows
//     nothing; an imbued form shows WndUseTrinity through GameScene.
//  2. The BODY button: applies BodyFormBuff with the chosen enchantment,
//     spends the armor charge, sets Crystal's durability and hides.
//  3. The MIND button: hides, installs MindForm's target selector (prompt and
//     effect), and the delivered cell zaps the wand and spends the charge.
//  4. The SPIRIT button: applies SpiritFormBuff with the chosen ring, spends
//     the charge and hides.
//  5. The Body Form round trip: BodyForm.onCast -> WndItemtypeSelect ->
//     WndItemConfirm writes the picked enchantment into Trinity's body slot
//     and casts the spell (spending tome charge).
//
// The buttons are clicked through real pointer events (the
// tests/ui/test_wnd_options.cpp pattern), so the RedButton wiring itself is
// covered. Headless HAL, plain checks, non-zero exit on failure.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemConfirm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseTrinity.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Signal.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace abilities = hero_ns::abilities;
namespace cleric = abilities::cleric;
namespace spells = hero_ns::spells;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace journal = game::journal;
namespace windows = game::windows;
namespace scenes = game::scenes;
namespace ui = game::ui;
namespace gutils = game::utils;
namespace noosa = spd::game::com::watabou::noosa;
namespace input = spd::game::com::watabou::input;
namespace wu = spd::game::com::watabou::utils;

using hero_ns::Hero;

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

void checkStr(const spd::String& got, const spd::String& want,
              const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

// JVM binary names (the port's -fno-rtti identity).
const char* const kBodyFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$"
	"BodyFormBuff";
const char* const kSpiritFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.SpiritForm$"
	"SpiritFormBuff";
const char* const kCrystal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal";

// A log listener, so the no_imbue warning's text is observable.
class LogProbe : public wu::Signal<spd::String>::Listener {
public:
	std::vector<std::string> lines;

	bool onSignal(const spd::String& text) override {
		lines.push_back(text.str());
		return false;
	}

	bool saw(const spd::String& text) const {
		for (const std::string& line : lines) {
			if (line == text.str()) return true;
		}
		return false;
	}
};

// The wand double: keeps Wand's own -fno-rtti identity (no override), so
// MindForm::targetSelector::wand() sees a real Wand, and records the effect.
class RecordingWand : public items::wands::Wand {
public:
	int zapCount = 0;

	static void setCurUser(Hero* user) { curUser = user; }

	void fx(const game::mechanics::Ballistica& bolt,
	        const spd::Ref<spd::game::com::watabou::utils::Callback>& callback)
		override {
		(void)bolt;
		if (callback != nullptr) callback->call();
	}
	void onZap(const game::mechanics::Ballistica& bolt) override {
		(void)bolt;
		++zapCount;
	}
	int chargesPerCast() override { return 1; }
};

// HolyTome's charge fields are protected; this exposes them for the round
// trip's charge-spend check.
class ProbeTome : public items::artifacts::HolyTome {
public:
	int chargeNow() const { return charge_; }
};

struct World {
	spd::Ref<Hero> hero;
	spd::Ref<testhero::TestLevel> level;
	spd::Ref<items::armor::WarriorArmor> armor;
	spd::Ref<cleric::Trinity> trinity;
};

World makeWorld() {
	World w;
	testhero::resetWorld();
	w.hero = spd::makeRef<Hero>();
	game::Dungeon::hero = w.hero;
	testhero::heroSlot() = w.hero.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	w.level = testhero::makeOpenLevel(9, 9);
	w.hero->pos = 40;
	w.hero->HP = w.hero->HT = 20;
	w.level->heroFOV.assign(static_cast<size_t>(w.level->length()), 1);
	w.armor = spd::makeRef<items::armor::WarriorArmor>();
	w.hero->belongings.armor_ = w.armor;
	w.trinity = spd::makeRef<cleric::Trinity>();
	w.hero->armorAbility = w.trinity;
	w.armor->charge = 200.0f;
	return w;
}

// The plain scene the button-body tests click in: no GameScene, so the hero
// has no sprite (Enchanting.show's headless early return) while the window's
// own camera still resolves pointer clicks.
spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

// Real pointer clicks, the tests/ui/test_wnd_options.cpp pattern.
void sendPointer(int x, int y, int id, input::PointerEvent::Type type,
                 int button) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, button));
	input::PointerEvent::processPointerEvents();
}

void clickAt(int x, int y) {
	sendPointer(x, y, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	sendPointer(x, y, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);
}

// Clicks the child at `index` (a RedButton/ItemButton laid out by its parent
// window) through its screen-space centre.
bool clickChild(ui::Window& wnd, int index) {
	if (index < 0 || index >= wnd.length) return false;
	const spd::Ref<noosa::Gizmo> child = wnd.get(index);
	if (child == nullptr) return false;
	noosa::Camera* const cam = child->camera();
	if (cam == nullptr) return false;
	// The clicked children are Components (RedButton, ItemButton, ItemSlot),
	// so their rectangle is Component's x_/y_/width_/height_ -- the same rect
	// Button::layout() copies into the pointer hot area. Visual's x/y fields
	// are a different rectangle and stay zero for a Component.
	const spd::game::com::watabou::noosa::ui::Component& component =
		static_cast<const spd::game::com::watabou::noosa::ui::Component&>(
			*child);
	const wu::Point screen =
		cam->cameraToScreen(component.centerX(), component.centerY());
	clickAt(screen.x, screen.y);
	return true;
}

// Clears all three imbued forms so each button test builds a one-button window
// (Java's WndUseTrinity adds one RedButton per non-null form).
void resetForms(cleric::Trinity& trinity) {
	trinity.setForm(cleric::Trinity::Form::BODY, nullptr);
	trinity.setForm(cleric::Trinity::Form::MIND, nullptr);
	trinity.setForm(cleric::Trinity::Form::SPIRIT, nullptr);
}

spd::Ref<ui::Window> lastWindow(scenes::GameScene& scene) {
	for (int i = scene.length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> g = scene.get(i);
		if (g != nullptr && ui::Window::isWindow(g.get())) {
			return std::static_pointer_cast<ui::Window>(g);
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// 1. Trinity::activate
// ---------------------------------------------------------------------------

void testActivate(World& w) {
	const spd::Ref<LogProbe> probe = spd::makeRef<LogProbe>();
	const spd::Ref<wu::Signal<spd::String>::Listener> listener = probe;
	gutils::GLog::update.add(listener);

	// No imbued form: Java logs no_imbue and shows nothing.
	w.trinity->use(*w.armor, *w.hero);
	check(!scenes::GameScene::showingWindow(),
	      "an empty Trinity shows no window");
	const spd::String expected =
		spd::String(gutils::GLog::WARNING) +
		game::messages::Messages::get(w.trinity->messageClass(),
		                              "no_imbue");
	check(probe->saw(expected),
	      "an empty Trinity logs the no_imbue warning");

	// One imbued form: WndUseTrinity is shown.
	w.trinity->setForm(cleric::Trinity::Form::BODY,
	                   spd::makeRef<items::weapon::enchantments::Crystal>());
	w.trinity->use(*w.armor, *w.hero);
	check(scenes::GameScene::showingWindow(),
	      "an imbued Trinity shows WndUseTrinity");

	const spd::Ref<ui::Window> shown =
		lastWindow(*scenes::GameScene::scene);
	check(shown != nullptr, "the shown window is on the scene");
	if (shown != nullptr) {
		shown->hide();
	}
	check(!scenes::GameScene::showingWindow(),
	      "hiding WndUseTrinity clears the window");

	gutils::GLog::update.remove(listener);
}

// ---------------------------------------------------------------------------
// 2-4. The three form buttons
// ---------------------------------------------------------------------------

void testBodyButton(World& w) {
	resetForms(*w.trinity);
	const spd::Ref<items::weapon::enchantments::Crystal> crystal =
		spd::makeRef<items::weapon::enchantments::Crystal>();
	w.trinity->setForm(cleric::Trinity::Form::BODY, crystal);

	const spd::Ref<windows::WndUseTrinity> wnd =
		spd::makeRef<windows::WndUseTrinity>(*w.trinity, *w.armor);
	// Only a body form is imbued, so the body button is child 5.
	g_scene->add(wnd);

	const float chargeUse = cleric::Trinity::trinityChargeUsePerEffect(*crystal);
	const float before = w.armor->charge;
	check(clickChild(*wnd, 5), "the body button exists and is clickable");

	check(!wnd->exists, "the body click hides the window");
	checkEq(w.armor->charge, static_cast<long long>(before - chargeUse),
	        "the body click spends the armor charge");

	const spd::Ref<buffs::Buff> buff = w.hero->buff(kBodyFormBuff);
	const spd::Ref<spells::BodyForm::BodyFormBuff> bodyBuff =
		std::static_pointer_cast<spells::BodyForm::BodyFormBuff>(buff);
	check(bodyBuff != nullptr, "the body click attaches BodyFormBuff");
	check(bodyBuff != nullptr && bodyBuff->effect == crystal,
	      "BodyFormBuff carries the chosen enchantment");
	check(bodyBuff != nullptr && bodyBuff->enchant() == crystal.get(),
	      "BodyFormBuff reads back as the enchantment");
	checkEq(static_cast<long long>(crystal->durability),
	        static_cast<long long>(
	            static_cast<float>(spells::BodyForm::duration()) * 1.5f),
	        "Crystal gets duration*1.5 durability");

	// Cleanup only: a missed click must not leave stale pointer areas for the
	// next section.
	if (wnd->exists) {
		wnd->hide();
	}
}

void testMindButton(World& w) {
	resetForms(*w.trinity);
	const spd::Ref<RecordingWand> wand = spd::makeRef<RecordingWand>();
	w.trinity->setForm(cleric::Trinity::Form::MIND, wand);

	const spd::Ref<windows::WndUseTrinity> wnd =
		spd::makeRef<windows::WndUseTrinity>(*w.trinity, *w.armor);
	// Only a mind form is imbued, so the mind button is child 5.
	g_scene->add(wnd);

	const float before = w.armor->charge;
	check(clickChild(*wnd, 5), "the mind button exists and is clickable");

	check(!wnd->exists, "the mind click hides the window");
	checkEq(w.armor->charge, static_cast<long long>(before),
	        "the mind click itself spends no charge");
	const spd::Ref<spells::MindForm::targetSelector> selector =
		wnd->mindSelector();
	check(selector != nullptr,
	      "the mind click prepares the target selector");
	check(selector != nullptr && selector->effect() == wand,
	      "the selector carries the chosen wand");
	checkStr(selector != nullptr ? selector->prompt() : spd::String(),
	         game::messages::Messages::get(
	             items::wands::Wand::staticMessageClass(), "prompt"),
	         "a wand effect prompts like a Wand");

	// Deliver a cell to the selector: the MindForm effect zaps the wand and
	// spends the charge.
	if (selector != nullptr) {
		RecordingWand::setCurUser(w.hero.get());
		const int zapBefore = wand->zapCount;
		selector->onSelect(42);
		checkEq(wand->zapCount, zapBefore + 1,
		        "the selected cell zaps the wand");
		checkEq(w.armor->charge,
		        static_cast<long long>(
		            before -
		            cleric::Trinity::trinityChargeUsePerEffect(*wand)),
		        "the selected cell spends the armor charge");
		RecordingWand::setCurUser(nullptr);
	}

	// Cleanup only: a missed click must not leave stale pointer areas for the
	// next section.
	if (wnd->exists) {
		wnd->hide();
	}
}

void testSpiritButton(World& w) {
	resetForms(*w.trinity);
	const spd::Ref<items::rings::RingOfWealth> ring =
		spd::makeRef<items::rings::RingOfWealth>();
	w.trinity->setForm(cleric::Trinity::Form::SPIRIT, ring);

	const spd::Ref<windows::WndUseTrinity> wnd =
		spd::makeRef<windows::WndUseTrinity>(*w.trinity, *w.armor);
	// Only a spirit form is imbued, so the spirit button is child 5.
	g_scene->add(wnd);

	const float chargeUse = cleric::Trinity::trinityChargeUsePerEffect(*ring);
	const float before = w.armor->charge;
	check(clickChild(*wnd, 5), "the spirit button exists and is clickable");

	check(!wnd->exists, "the spirit click hides the window");
	checkEq(w.armor->charge, static_cast<long long>(before - chargeUse),
	        "the spirit click spends the armor charge");

	const spd::Ref<buffs::Buff> buff = w.hero->buff(kSpiritFormBuff);
	const spd::Ref<spells::SpiritForm::SpiritFormBuff> spiritBuff =
		std::static_pointer_cast<spells::SpiritForm::SpiritFormBuff>(buff);
	check(spiritBuff != nullptr, "the spirit click attaches SpiritFormBuff");
	check(spiritBuff != nullptr && spiritBuff->effect == ring,
	      "SpiritFormBuff carries the chosen ring");

	// Cleanup only: a missed click must not leave stale pointer areas for the
	// next section.
	if (wnd->exists) {
		wnd->hide();
	}
}

// ---------------------------------------------------------------------------
// 5. The Body Form round trip: onCast -> WndItemtypeSelect -> WndItemConfirm
// ---------------------------------------------------------------------------

void testBodyFormRoundTrip(World& w) {
	// Keep Crystal's registration linked (the registry factory is created in
	// Crystal.cpp's static init, which nothing else in this binary references).
	const spd::Ref<items::weapon::enchantments::Crystal> anchor =
		spd::makeRef<items::weapon::enchantments::Crystal>();
	(void)anchor;

	// Start empty: a body form left over from an earlier section would make
	// the post-confirm checks pass trivially.
	w.trinity->setForm(cleric::Trinity::Form::BODY, nullptr);

	game::Statistics::itemTypesDiscovered.clear();
	const spd::Class* const crystalClass = spd::findClass(kCrystal);
	check(crystalClass != nullptr, "Crystal is registered");
	game::Statistics::itemTypesDiscovered.add(crystalClass);

	const spd::Ref<ProbeTome> tome = spd::makeRef<ProbeTome>();
	const int tomeChargeBefore = tome->chargeNow();

	// Body Form opens the item-type window on the live scene.
	spells::BodyForm::INSTANCE.onCast(*tome, *w.hero);
	check(scenes::GameScene::showingWindow(),
	      "Body Form's onCast shows the item-type window");

	const spd::Ref<ui::Window> selectWnd =
		lastWindow(*scenes::GameScene::scene);
	check(selectWnd != nullptr, "the item-type window is on the scene");

	// Its first ItemButton (child 5, after the five WndTitledMessage
	// children) opens WndItemConfirm for the option.
	bool opened = false;
	spd::Ref<ui::Window> confirmWnd;
	if (selectWnd != nullptr) {
		check(clickChild(*selectWnd, 5),
		      "the first item-type option is clickable");
		confirmWnd = lastWindow(*scenes::GameScene::scene);
		opened = confirmWnd != nullptr && confirmWnd != selectWnd;
	}
	check(opened, "clicking an option opens WndItemConfirm");

	if (opened) {
		// The confirm button writes the enchantment into Trinity's body slot
		// and casts the spell.
		check(clickChild(*confirmWnd, 5),
		      "the confirm button is clickable");

		const spd::Ref<spd::Bundlable> body =
			w.trinity->formAt(cleric::Trinity::Form::BODY);
		check(body != nullptr,
		      "the round trip fills Trinity's body form");
		check(body != nullptr &&
		          std::strcmp(body->javaClassName(), kCrystal) == 0,
		      "the body form is the chosen Crystal enchantment");
		check(tome->chargeNow() < tomeChargeBefore,
		      "the confirm casts the spell and spends tome charge");
	}

	game::Statistics::itemTypesDiscovered.clear();
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ----------------------------------------------------------------
	// A. The live GameScene flow: activate and the item-type round trip.
	// ----------------------------------------------------------------
	{
		World w = makeWorld();
		w.hero->ready_ = true;
		game::Dungeon::observe();
		scenes::GameScene::setFallbackSceneFactory(nullptr);

		noosa::Game game(&scenes::GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(1.0f / 60.0f);
		for (int frame = 0; frame < 40; ++frame) {
			game.render();
		}

		if (scenes::GameScene::scene == nullptr) {
			std::fprintf(stderr, "FAIL: the GameScene boots\n");
			game.destroy();
			return 1;
		}

		testActivate(w);
		testBodyFormRoundTrip(w);

		game.destroy();
		check(scenes::GameScene::scene == nullptr,
		      "destroy() clears the active scene");
		testhero::resetWorld();
	}

	// ----------------------------------------------------------------
	// B. The form button bodies: a plain scene, so the hero has no sprite.
	// ----------------------------------------------------------------
	{
		noosa::Game game(sceneFactory, 480, 320);
		game.create();
		game.render();

		World w = makeWorld();
		testBodyButton(w);
		testMindButton(w);
		testSpiritButton(w);

		game.destroy();
		testhero::resetWorld();
	}

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
