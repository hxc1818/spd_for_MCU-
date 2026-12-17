// Wave 41 lane D tests: the remaining gameplay seams.
//
// WHAT THIS PINS
//   1. Artifact::transferUpgrade - Java's 0..10 display-scale conversion
//      round((transferLvl*levelCap)/10f) with Math.round's half-up rule, and
//      the upgrade() it forwards to (including the 0 upgrade).
//   2. Crystal::repair(null, ...) - Java's `null instanceof MissileWeapon`
//      is false, so a null weapon takes exactly the durability branch a
//      non-missile Weapon takes; the visual heuristic lag is pinned too.
//   3. Lucky's deterministic proc with a fixed RNG seed: exactly one draw,
//      the branch that draw implies, and the same outcome on a re-run; plus
//      genLoot()/LuckProc::genLoot() delegating to
//      RingOfWealth::genConsumableDrop(-5) deterministically.
//   4. One WndItemConfirm flow - the instanceof chain that picks the Trinity
//      form, the item name/text resolution, and the confirm button the
//      window builds.
//   5. Trinity's port-only form accessors and its HeroIcon override.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemConfirm.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/utils/Random.h"

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace weapon = items::weapon;
namespace enchantments = weapon::enchantments;
namespace melee = weapon::melee;
namespace missiles = weapon::missiles;
namespace spells = actors::hero::spells;
namespace windows = spdn::windows;
namespace ui = spdn::ui;
namespace utils = spd::game::com::watabou::utils;
namespace noosa = spd::game::com::watabou::noosa;
namespace rings = items::rings;
namespace cleric = actors::hero::abilities::cleric;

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

void checkInt(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures.
// ---------------------------------------------------------------------------

// Artifact's levelCap is protected (Java private); a subclass can configure
// it, which is exactly what a concrete artifact's initializer does.
class TestArtifact : public items::artifacts::Artifact {
public:
	void configure(int cap) {
		levelCap = cap;
		levelKnown = true;
	}
};

class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave41.TestChar";
	}
	bool act() override { return false; }
	int32_t attackSkill(Char* target) override {
		(void)target;
		return 10;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return 0;
	}
	int32_t damageRoll() override { return 5; }
	int32_t drRoll() override { return 0; }
};

void seedRandom(int64_t seed) {
	utils::Random::resetGenerators();
	utils::Random::pushGenerator(seed);
}

// ---------------------------------------------------------------------------
// 1. Artifact::transferUpgrade.
// ---------------------------------------------------------------------------

void testTransferUpgrade() {
	TestArtifact artifact;
	artifact.configure(20);

	// round(3*20/10) = 6 on a 0..10 display scale: visiblyUpgraded() = 3.
	artifact.transferUpgrade(3);
	checkInt(artifact.level(), 6, "transferUpgrade(3) at cap 20 upgrades 6");
	checkInt(artifact.visiblyUpgraded(), 3,
	         "the transferred level is the displayed level");

	// 6 + round(7*20/10) = 20.
	artifact.transferUpgrade(7);
	checkInt(artifact.level(), 20, "a second transfer stacks on the level");
	checkInt(artifact.visiblyUpgraded(), 10,
	         "cap 20 displays as 10");

	// Java Math.round(0.5f) is 1 (half up).
	TestArtifact half;
	half.configure(5);
	half.transferUpgrade(1);
	checkInt(half.level(), 1, "round(0.5) is half-up, not truncating");

	// round(1.5f) = 2.
	TestArtifact oneAndAHalf;
	oneAndAHalf.configure(15);
	oneAndAHalf.transferUpgrade(1);
	checkInt(oneAndAHalf.level(), 2, "round(1.5) is 2");

	// A zero transfer is Java's upgrade(0): the loop runs no times.
	TestArtifact unchanged;
	unchanged.configure(20);
	unchanged.transferUpgrade(0);
	checkInt(unchanged.level(), 0, "transferUpgrade(0) upgrades nothing");
}

// ---------------------------------------------------------------------------
// 2. Crystal::repair(null, ...).
// ---------------------------------------------------------------------------

void testCrystalRepairNull() {
	const spd::Ref<enchantments::Crystal> crystal =
		spd::makeRef<enchantments::Crystal>();

	crystal->setDurability(50.0f);
	crystal->repair(nullptr, false, 20.0f);
	checkNear(crystal->durability, 70.0f, "null repair adds the amount");
	checkNear(crystal->visualDurability, 60.0f,
	          "the visual heuristic lags up to 10 points");

	crystal->repair(nullptr, false, 100.0f);
	checkNear(crystal->durability, 100.0f, "repair clamps durability at 100");
	checkNear(crystal->visualDurability, 100.0f,
	          "a full repair snaps the heuristic to 100");

	// Java's `w instanceof MissileWeapon` is false for null, so null and a
	// non-missile weapon must be the same arithmetic.
	const spd::Ref<enchantments::Crystal> viaWeapon =
		spd::makeRef<enchantments::Crystal>();
	viaWeapon->setDurability(35.0f);
	const spd::Ref<melee::WornShortsword> sword =
		spd::makeRef<melee::WornShortsword>();
	viaWeapon->repair(*sword, false, 12.0f);

	const spd::Ref<enchantments::Crystal> viaNull =
		spd::makeRef<enchantments::Crystal>();
	viaNull->setDurability(35.0f);
	viaNull->repair(nullptr, false, 12.0f);

	checkNear(viaNull->durability, viaWeapon->durability,
	          "null takes the same durability branch as a weapon");
	checkNear(viaNull->visualDurability, viaWeapon->visualDurability,
	          "null takes the same heuristic branch as a weapon");
}

// ---------------------------------------------------------------------------
// 3. Lucky determinism (the genLoot seam's RNG discipline).
// ---------------------------------------------------------------------------

void testLuckyDeterminism() {
	const spd::Ref<enchantments::Lucky> lucky =
		spd::makeRef<enchantments::Lucky>();
	const spd::Ref<weapon::Weapon> w =
		spd::makeRef<melee::WornShortsword>();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	const int64_t kSeed = 0x41D;

	// The first draw on this seed decides Java's `Random.Float() <
	// procChance`; at level 0 procChance = 4/40 = 0.1.
	seedRandom(kSeed);
	const float firstDraw = utils::Random::Float();
	const float drawAfterOne = utils::Random::Float();
	utils::Random::popGenerator();

	auto run = [&](bool& hasProc, int& ringLevel, float& nextDraw) {
		seedRandom(kSeed);
		lucky->proc(*w, *attacker, *defender, 5);
		const spd::Ref<buffs::Buff> proc = defender->buff(
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
			"enchantments.Lucky$LuckProc");
		hasProc = proc != nullptr;
		ringLevel = hasProc
		                ? static_cast<enchantments::Lucky::LuckProc*>(
		                      proc.get())
		                      ->ringLevel
		                : 0;
		nextDraw = utils::Random::Float();
		utils::Random::popGenerator();
	};

	bool hasProcA = false;
	int ringA = 0;
	float nextA = 0.0f;
	run(hasProcA, ringA, nextA);

	bool hasProcB = false;
	int ringB = 0;
	float nextB = 0.0f;
	run(hasProcB, ringB, nextB);

	check(hasProcA == (firstDraw < 0.1f),
	      "the seeded draw decides the proc branch");
	check(hasProcA == hasProcB, "the same seed takes the same branch");
	checkInt(ringA, ringB, "the same seed gives the same LuckProc level");
	if (hasProcA) {
		checkInt(ringA, -5, "the default proc is ring level -5");
	}
	check(nextA == nextB, "the same seed leaves the same RNG tail");
	check(nextA == drawAfterOne,
	      "Lucky::proc consumes exactly one RNG draw");
}

// ---------------------------------------------------------------------------
// 3b. Lucky::genLoot / LuckProc::genLoot (RingOfWealth's tables).
// ---------------------------------------------------------------------------

// A seed whose FIRST Random.Float() draw is safely below 0.5f. At ring level
// -5 the low-consumable band is roll < 0.8, so the drop only touches the
// fully ported low table (the mid/high tables still have unported branches).
int64_t seedForLowConsumable() {
	for (int64_t seed = 1; seed <= 5000; ++seed) {
		seedRandom(seed);
		const bool low = utils::Random::Float() < 0.5f;
		utils::Random::popGenerator();
		if (low) {
			return seed;
		}
	}
	return -1;
}

void testGenLootDeterminism() {
	const char* const kLuckProc =
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Lucky$LuckProc";

	const int64_t seed = seedForLowConsumable();
	check(seed > 0, "genLoot: found a low-consumable seed");
	if (seed <= 0) {
		return;
	}

	seedRandom(seed);
	const spd::Ref<items::Item> lootA = enchantments::Lucky::genLoot();
	utils::Random::popGenerator();

	seedRandom(seed);
	const spd::Ref<items::Item> lootB = enchantments::Lucky::genLoot();
	utils::Random::popGenerator();

	check(lootA != nullptr && lootB != nullptr, "genLoot returns an item");
	if (lootA == nullptr || lootB == nullptr) {
		return;
	}
	checkStr(lootA->javaClassName(), lootB->javaClassName(),
	         "genLoot is deterministic under a fixed RNG");
	checkInt(lootA->quantity(), lootB->quantity(),
	         "genLoot quantity is deterministic under a fixed RNG");

	// ...and it is exactly RingOfWealth's level -5 table (80% common,
	// 20% uncommon, 0% rare).
	seedRandom(seed);
	const spd::Ref<items::Item> direct =
		rings::RingOfWealth::genConsumableDrop(-5);
	utils::Random::popGenerator();
	checkStr(direct->javaClassName(), lootA->javaClassName(),
	         "Lucky::genLoot delegates to genConsumableDrop(-5)");
	checkInt(direct->quantity(), lootA->quantity(),
	         "the delegated drop keeps the same quantity");

	// LuckProc::genLoot detaches first and rolls with its own ring level.
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	const spd::Ref<enchantments::Lucky::LuckProc> proc =
		spd::makeRef<enchantments::Lucky::LuckProc>();
	proc->attachTo(*ch);
	proc->ringLevel = -5;
	seedRandom(seed);
	const spd::Ref<items::Item> procLoot = proc->genLoot();
	utils::Random::popGenerator();
	check(ch->buff(kLuckProc) == nullptr,
	      "LuckProc::genLoot detaches the buff first");
	check(procLoot != nullptr &&
	          std::strcmp(procLoot->javaClassName(),
	                      lootA->javaClassName()) == 0,
	      "LuckProc::genLoot rolls with its ring level");
}

// ---------------------------------------------------------------------------
// 4. WndItemConfirm.
// ---------------------------------------------------------------------------

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

void testWndItemConfirm() {
	using FormSlot = windows::WndItemConfirm::FormSlot;

	// getText() appends Trinity's use text, which reads
	// Dungeon.hero.armorAbility's charge use: install the same minimal hero +
	// Trinity the game has when the window opens.
	const spd::Ref<actors::hero::Hero> h =
		spd::makeRef<actors::hero::Hero>();
	spdn::Dungeon::hero = h;
	h->armorAbility = spd::makeRef<cleric::Trinity>();

	const spd::Ref<melee::WornShortsword> sword =
		spd::makeRef<melee::WornShortsword>();
	check(windows::WndItemConfirm::formSlotFor(*sword) ==
	          FormSlot::BODY_ENCHANTMENT,
	      "a melee weapon fills the body enchantment slot");

	const spd::Ref<items::armor::ClothArmor> armor =
		spd::makeRef<items::armor::ClothArmor>();
	check(windows::WndItemConfirm::formSlotFor(*armor) ==
	          FormSlot::BODY_GLYPH,
	      "armor fills the body glyph slot");

	const spd::Ref<items::wands::WandOfMagicMissile> wand =
		spd::makeRef<items::wands::WandOfMagicMissile>();
	check(windows::WndItemConfirm::formSlotFor(*wand) == FormSlot::MIND,
	      "a wand fills the mind slot");

	const spd::Ref<missiles::ThrowingKnife> knife =
		spd::makeRef<missiles::ThrowingKnife>();
	check(windows::WndItemConfirm::formSlotFor(*knife) == FormSlot::MIND,
	      "a missile weapon fills the mind slot");

	const spd::Ref<items::rings::RingOfMight> ring =
		spd::makeRef<items::rings::RingOfMight>();
	check(windows::WndItemConfirm::formSlotFor(*ring) == FormSlot::SPIRIT,
	      "a ring fills the spirit slot");

	// getName/getText read the enchantment, not the carrier weapon; getText
	// appends Trinity's use text for the enchantment's class (Java :489).
	const spd::Ref<enchantments::Lucky> lucky =
		spd::makeRef<enchantments::Lucky>();
	sword->enchant(lucky);
	checkStr(windows::WndItemConfirm::getName(*sword).str(),
	         lucky->name().str().c_str(),
	         "getName uses the melee weapon's enchantment");
	const std::string expectedText =
		(lucky->desc() + spd::String("\n\n") +
		 cleric::Trinity::trinityItemUseText(*lucky))
			.str();
	checkStr(windows::WndItemConfirm::getText(*sword).str(),
	         expectedText.c_str(),
	         "getText is the enchantment desc plus its Trinity use text");

	// The window itself: the titled message plus one confirm RedButton.
	const spd::Ref<items::artifacts::HolyTome> tome =
		spd::makeRef<items::artifacts::HolyTome>();
	const spd::Ref<windows::WndItemConfirm> wnd =
		spd::makeRef<windows::WndItemConfirm>(
			nullptr, spd::Ref<items::Item>(sword), *tome,
			spells::BodyForm::INSTANCE);
	g_scene->add(wnd);
	check(wnd->length >= 6, "the confirm window owns its extra button");
	if (wnd->length >= 6) {
		ui::RedButton* const confirm =
			static_cast<ui::RedButton*>(wnd->get(5).get());
		check(confirm != nullptr, "the confirm button is the red button");
		if (confirm != nullptr) {
			checkStr(confirm->text(),
			         spdn::messages::Messages::get(
			             windows::WndItemConfirm::itemConfirmMessageClass(),
			             "body")
			             .str()
			             .c_str(),
			         "BodyForm's confirm text is the body message");
		}
	}
}

// ---------------------------------------------------------------------------
// 5. Trinity's form accessors (the windows' bridge to the private fields).
// ---------------------------------------------------------------------------

void testTrinityFormAccessors() {
	const spd::Ref<cleric::Trinity> trinity =
		spd::makeRef<cleric::Trinity>();

	check(trinity->formAt(cleric::Trinity::Form::BODY) == nullptr,
	      "a fresh Trinity has no body form");
	check(trinity->formAt(cleric::Trinity::Form::MIND) == nullptr,
	      "a fresh Trinity has no mind form");
	check(trinity->formAt(cleric::Trinity::Form::SPIRIT) == nullptr,
	      "a fresh Trinity has no spirit form");

	const spd::Ref<enchantments::Lucky> lucky =
		spd::makeRef<enchantments::Lucky>();
	trinity->setForm(cleric::Trinity::Form::BODY, lucky);
	check(trinity->formAt(cleric::Trinity::Form::BODY) == lucky,
	      "setForm stores the body form");
	check(trinity->formAt(cleric::Trinity::Form::MIND) == nullptr,
	      "setForm leaves the other slots alone");

	const spd::Ref<items::rings::RingOfMight> ring =
		spd::makeRef<items::rings::RingOfMight>();
	trinity->setForm(cleric::Trinity::Form::SPIRIT, ring);
	check(trinity->formAt(cleric::Trinity::Form::SPIRIT) == ring,
	      "setForm stores the spirit form");

	checkInt(trinity->icon(), ui::HeroIcon::TRINITY,
	         "Trinity's icon is HeroIcon.TRINITY");
}

}  // namespace

int main() {
	testTransferUpgrade();
	testCrystalRepairNull();
	testLuckyDeterminism();
	testGenLootDeterminism();
	testTrinityFormAccessors();

	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	spd::game::com::watabou::noosa::Game game(sceneFactory, 480, 320);	game.create();
	game.render();

	testWndItemConfirm();

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave41_gameplay_seams: all %d checks passed\n", g_checks);
	return 0;
}
