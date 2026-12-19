// SPD-MCU -- Wave 43 lane C: hero forms (MindForm selector, BodyFormBuff
// effect family) and the ArmorAbility icon base.
//
// WHAT THIS PINS
//  1. ArmorAbility::icon()'s base body is HeroIcon::NONE (ArmorAbility.java
//     :107-109), no longer a fatal stub -- test_talent_fatal dropped that case.
//  2. BodyFormBuff::enchant()/glyph(): a weapon enchantment reads back as the
//     enchantment and not as a glyph, a glyph the other way around, and a
//     non-form Bundlable (or null) is neither.
//  3. MindForm.targetSelector's onSelect/prompt: null and non-matching
//     effects do nothing, a self-target is rejected before the effect, an
//     under-charged wand fizzles, an accepted wand zap applies the effect,
//     spends the wand charge and the Trinity armor charge, and an accepted
//     thrown weapon casts at the target and spends the armor charge.
//  4. The form icons now resolve through the ported constant tables
//     (HeroIcon / BuffIndicator) instead of copied literals.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <vector>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace abilities = hero_ns::abilities;
namespace cleric = abilities::cleric;
namespace spells = hero_ns::spells;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace messages = game::messages;
namespace ui = game::ui;

using hero_ns::Hero;
using hero_ns::Talent;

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

spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h = spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

// The wand double: it keeps Wand's own -fno-rtti identity (no override), so
// targetSelector::wand() sees a real Wand, and it records the effect seams.
// Item::curUser is a protected static (Item.h); this subclass is the test
// seam, the HoneyedProbe precedent.
class RecordingWand : public items::wands::Wand {
public:
	int fxCount = 0;
	int zapCount = 0;
	int chargesPerCastValue = 1;

	static void setCurUser(Hero* user) { curUser = user; }

	void fx(const game::mechanics::Ballistica& bolt,
	        const spd::Ref<spd::game::com::watabou::utils::Callback>& callback)
		override {
		(void)bolt;
		++fxCount;
		if (callback != nullptr) callback->call();
	}
	void onZap(const game::mechanics::Ballistica& bolt) override {
		(void)bolt;
		++zapCount;
	}
	int chargesPerCast() override { return chargesPerCastValue; }
};

// The thrown double: MissileWeapon::PlaceHolder is concrete, and cast() is
// the Item seam the port cannot run headlessly.
class RecordingThrown
	: public items::weapon::missiles::MissileWeapon::PlaceHolder {
public:
	int castCount = 0;
	int32_t lastCell = -1;

	void cast(Hero* user, int32_t dst) override {
		(void)user;
		++castCount;
		lastCell = dst;
	}
};

struct World {
	spd::Ref<testhero::TestHero> hero;
	spd::Ref<testhero::TestLevel> level;
	spd::Ref<items::armor::WarriorArmor> armor;
};

World makeWorld() {
	World w;
	w.hero = makeHero();
	w.level = testhero::makeOpenLevel(9, 9);
	w.hero->pos = 40;
	w.hero->HP = w.hero->HT = 20;
	w.level->heroFOV.assign(static_cast<size_t>(w.level->length()), 1);
	w.armor = spd::makeRef<items::armor::WarriorArmor>();
	w.hero->belongings.armor_ = w.armor;
	w.hero->armorAbility = spd::makeRef<cleric::Trinity>();
	return w;
}

// ---------------------------------------------------------------------------
// 1. ArmorAbility::icon() base
// ---------------------------------------------------------------------------

class IconlessAbility : public abilities::ArmorAbility {
public:
	const char* javaClassName() const override {
		return "com.testwave43.IconlessAbility";
	}
	std::vector<Talent> talents() override { return {}; }

protected:
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t cell) override {
		(void)armor;
		(void)hero;
		(void)cell;
	}
};

void testArmorAbilityBaseIcon() {
	const spd::Ref<IconlessAbility> ability =
		spd::makeRef<IconlessAbility>();
	checkEq(ability->icon(), ui::HeroIcon::NONE,
	        "the base ArmorAbility icon is HeroIcon.NONE");
}

// ---------------------------------------------------------------------------
// 2. BodyFormBuff::enchant()/glyph()
// ---------------------------------------------------------------------------

void testBodyFormBuffEffectFamilies() {
	// Linker anchors: the catalog resolves a class only when its registration
	// is linked, and nothing else in this binary constructs these.
	const spd::Ref<items::weapon::enchantments::Crystal> crystal =
		spd::makeRef<items::weapon::enchantments::Crystal>();
	const spd::Ref<items::armor::glyphs::Flow> flow =
		spd::makeRef<items::armor::glyphs::Flow>();

	spells::BodyForm::BodyFormBuff buff;

	check(buff.enchant() == nullptr && buff.glyph() == nullptr,
	      "no effect is neither enchantment nor glyph");

	buff.setEffect(crystal);
	check(buff.enchant() == crystal.get(),
	      "an enchantment reads back as the enchantment");
	check(buff.glyph() == nullptr, "an enchantment is not a glyph");

	buff.setEffect(flow);
	check(buff.glyph() == flow.get(), "a glyph reads back as the glyph");
	check(buff.enchant() == nullptr, "a glyph is not an enchantment");

	// Java: a non-form Bundlable is neither.
	buff.setEffect(spd::makeRef<buffs::Barrier>());
	check(buff.enchant() == nullptr && buff.glyph() == nullptr,
	      "a non-form Bundlable is neither enchantment nor glyph");

	buff.setEffect(nullptr);
	check(buff.enchant() == nullptr && buff.glyph() == nullptr,
	      "a null effect is neither enchantment nor glyph");
}

// ---------------------------------------------------------------------------
// 3. MindForm.targetSelector
// ---------------------------------------------------------------------------

// No effect or a non-wand/non-thrown effect: both branches are skipped, and
// no hero or level is required (Java only touches Dungeon.hero inside them).
void testMindSelectorRejects() {
	testhero::resetWorld();
	spells::MindForm::targetSelector selector;

	selector.onSelect(std::nullopt);
	selector.onSelect(42);
	check(true, "an empty selector ignores null and non-null targets");

	checkStr(
		selector.prompt(),
		messages::Messages::get(items::Item::staticMessageClass(), "prompt"),
		"without a wand the selector prompts like an Item");

	selector.setEffect(spd::makeRef<buffs::Barrier>());
	selector.onSelect(42);
	check(true, "a non-form effect is ignored");
	checkStr(
		selector.prompt(),
		messages::Messages::get(items::Item::staticMessageClass(), "prompt"),
		"a non-wand effect still prompts like an Item");
}

void testMindSelectorWandAccepted() {
	World w = makeWorld();
	const spd::Ref<RecordingWand> wand = spd::makeRef<RecordingWand>();
	spells::MindForm::targetSelector selector;
	selector.setEffect(wand);

	checkStr(
		selector.prompt(),
		messages::Messages::get(items::wands::Wand::staticMessageClass(),
		                        "prompt"),
		"a wand effect prompts like a Wand");

	// wand() prepares the effect: level = effectLevel() (2 at 0 points),
	// charges topped up, identified.
	checkEq(wand->level(), 2, "the selector sets the wand to effect level");
	checkEq(wand->curCharges, wand->maxCharges,
	        "the selector tops up the wand's charges");

	RecordingWand::setCurUser(w.hero.get());
	w.armor->charge = 60.0f;

	selector.onSelect(42);
	checkEq(wand->zapCount, 1, "an accepted target applies the wand effect");
	checkEq(wand->curCharges, wand->maxCharges - 1,
	        "wandUsed spends one wand charge");
	checkEq(static_cast<long long>(w.armor->charge), 60 - 25,
	        "an accepted wand zap spends Trinity's base charge");

	// Self-target: rejected before the effect, no charge spent.
	const int zapBefore = wand->zapCount;
	const float chargeBefore = w.armor->charge;
	selector.onSelect(w.hero->pos);
	checkEq(wand->zapCount, zapBefore,
	        "a self-target is rejected before the effect");
	checkEq(static_cast<long long>(w.armor->charge),
	        static_cast<long long>(chargeBefore),
	        "a self-target spends no armor charge");

	// Under-charged: tryToZap fizzles (chargesPerCast above the topped-up max).
	wand->chargesPerCastValue = 100;
	selector.onSelect(42);
	checkEq(wand->zapCount, zapBefore, "an under-charged wand fizzles");

	RecordingWand::setCurUser(nullptr);
}

void testMindSelectorThrownAccepted() {
	World w = makeWorld();
	const spd::Ref<RecordingThrown> thrown = spd::makeRef<RecordingThrown>();
	spells::MindForm::targetSelector selector;
	selector.setEffect(thrown);

	w.armor->charge = 60.0f;
	selector.onSelect(42);

	checkEq(thrown->castCount, 1, "an accepted target casts the thrown weapon");
	checkEq(thrown->lastCell, 42, "the thrown weapon casts at the target");
	check(thrown->spawnedForEffect,
	      "the selector marks the thrown weapon as spawned for effect");
	checkEq(thrown->level(), 2,
	        "the selector sets the thrown weapon's level");
	checkEq(static_cast<long long>(w.armor->charge), 60 - 25,
	        "an accepted throw spends Trinity's base charge");
}

// ---------------------------------------------------------------------------
// 4. The form icons
// ---------------------------------------------------------------------------

void testFormIcons() {
	checkEq(spells::BodyForm::INSTANCE.icon(), ui::HeroIcon::BODY_FORM,
	        "BodyForm icon is HeroIcon.BODY_FORM");
	checkEq(spells::MindForm::INSTANCE.icon(), ui::HeroIcon::MIND_FORM,
	        "MindForm icon is HeroIcon.MIND_FORM");
	checkEq(spells::SpiritForm::INSTANCE.icon(), ui::HeroIcon::SPIRIT_FORM,
	        "SpiritForm icon is HeroIcon.SPIRIT_FORM");

	spells::BodyForm::BodyFormBuff bodyBuff;
	checkEq(bodyBuff.icon(), ui::BuffIndicator::TRINITY_FORM,
	        "BodyFormBuff icon is BuffIndicator.TRINITY_FORM");
	spells::SpiritForm::SpiritFormBuff spiritBuff;
	checkEq(spiritBuff.icon(), ui::BuffIndicator::TRINITY_FORM,
	        "SpiritFormBuff icon is BuffIndicator.TRINITY_FORM");

	cleric::AscendBuff ascendBuff;
	checkEq(ascendBuff.icon(), ui::BuffIndicator::ASCEND,
	        "AscendBuff icon is BuffIndicator.ASCEND");
	// The headless guard: no target, no sprite, no-op.
	ascendBuff.fx(true);
	check(true, "AscendBuff::fx with no sprite is a no-op");
}

}  // namespace

int main() {
	testArmorAbilityBaseIcon();
	testBodyFormBuffEffectFamilies();
	testMindSelectorRejects();
	testMindSelectorWandAccepted();
	testMindSelectorThrownAccepted();
	testFormIcons();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
