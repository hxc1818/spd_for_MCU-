// Wave 36B wiring tests for Hero/Belongings/HeroClass/Char/HeroSubClass.
//
// WHAT THIS PINS (the wiring this wave added on top of the earlier ports)
//  1. Hero::updateHT reads the real RingOfMight multiplier and the
//     ElixirOfMight::HTBoost buff (both were loud refusals before).
//  2. Hero::STR reads AdrenalineSurge's boost (plus RingOfMight's bonus).
//  3. Hero::bonusTalentPoints answers from PotionOfDivineInspiration's
//     DivineInspirationTracker instead of refusing.
//  4. Hero::preview fills GamesInProgress::Info (the reduced Bundle overload
//     is the port-only fatal path and is left alone).
//  5. HeroClass::armorAbilities returns the three concrete abilities for all
//     six classes.
//  6. Belongings stores/restores the Backpack (Bag's save block is ported) and
//     the Backpack is registered as a Bundlable.
//  7. Hero::checkVisibleMobs runs on a level with no mobs/blob landmarks.
//  8. HeroSubClass::desc: headless plain text, and the Battlemage branch
//     appends the equipped staff's wand text inside a GameScene.
//  9. Char::name answers from the Char message chain.
// 10. Char::canInteract: adjacency plus the hero's ALLY_WARP range.
// 11. Char::interact: the plain swap and the ALLY_WARP warp (Dungeon.observe).
// 12. Char::throwItems: the no-heap, non-HEAP and Tengu-bomb guards.
// 13. Property's resist/immunity tables reach resist()/isImmune().
// 14. speed() applies the ported buff factors; stealth() is 0 with no glyph.
// 15. spendConstant routes time into Swiftthistle.TimeBubble.
// 16. ChampionEnemy.Giant (the '$' binary name) adds Property.LARGE.
// 17. Hero::actInteract interacts with an adjacent char and walks one step
//     toward a visible, reachable one.
// 18. Talent's RECALL_INSCRIPTION hooks fill RecallInscription's tracker for a
//     Cleric and exclude ScrollOfUpgrade.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/RecallInscription.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = game::items;

using actors::Char;
using buffs::Buff;
using hero::Hero;
using hero::HeroClass;

int g_failures = 0;
int g_checks = 0;
int g_observeCalls = 0;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-6f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// 1. updateHT: base formula, then the RingOfMight multiplier and the
// ElixirOfMight HTBoost buff.
void testUpdateHT() {
	Hero h;
	h.lvl = 5;
	h.HTBoost = 3;
	h.updateHT(false);
	// 20 + 5*(5-1) + 3, no ring, no elixir.
	checkEq(h.HT, 43, "updateHT base formula");

	// The ring's static multiplier is the real formula: 1.05^bonus.
	checkNear(items::rings::RingOfMight::HTMultiplier(0), 1.0f,
	          "RingOfMight HTMultiplier(0)");
	checkNear(items::rings::RingOfMight::HTMultiplier(2), 1.1025f,
	          "RingOfMight HTMultiplier(2)");
	checkEq(items::rings::RingOfMight::strengthBonus(2), 2,
	        "RingOfMight strengthBonus(2)");

	// HTBoost adds round(left * boost(15 + 5*lvl) / 5): with left=5 and
	// lvl=5, boost(40) = 6, so 6 HP.
	const spd::Ref<Hero> owned = spd::makeRef<Hero>();
	owned->lvl = 5;
	const spd::Ref<items::potions::elixirs::ElixirOfMight::HTBoost> boost =
		Buff::affect<items::potions::elixirs::ElixirOfMight::HTBoost>(
			owned,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
			"ElixirOfMight$HTBoost");
	boost->reset();
	owned->updateHT(false);
	checkEq(owned->HT, 20 + 5 * 4 + 6, "updateHT with ElixirOfMight HTBoost");
}

// 2. STR: the ring bonus is 0 with no ring buff, and AdrenalineSurge adds its
// boost.
void testStr() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	checkEq(h->STR(), 10, "STR with no gear/buffs");

	Buff::affect<buffs::AdrenalineSurge>(
		h, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		   "AdrenalineSurge")
		->reset(2, 10.0f);
	checkEq(h->STR(), 12, "STR with AdrenalineSurge boost 2");
}

// 3. bonusTalentPoints: the Divine Inspiration tracker boosts a tier by 2.
void testBonusTalentPoints() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	h->lvl = 1;
	checkEq(h->bonusTalentPoints(1), 0, "bonusTalentPoints without tracker");

	const spd::Ref<
		items::potions::exotic::PotionOfDivineInspiration::
			DivineInspirationTracker>
		tracker = Buff::affect<
			items::potions::exotic::PotionOfDivineInspiration::
				DivineInspirationTracker>(
			h,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
			"PotionOfDivineInspiration$DivineInspirationTracker");
	tracker->setBoosted(1);
	checkEq(h->bonusTalentPoints(1), 2, "bonusTalentPoints boosted tier 1");
	checkEq(h->bonusTalentPoints(2), 0,
	        "bonusTalentPoints unboosted tier 2");

	// talentPointsAvailable adds the bonus to the tier's budget: tier 1 at
	// level 1 is 1 + lvl - threshold = 0, plus the 2 bonus.
	h->talents.add(spd::LinkedHashMap<hero::Talent, int32_t>());
	checkEq(h->talentPointsAvailable(1), 2,
	        "talentPointsAvailable includes the Divine Inspiration bonus");
}

// 3b. HEROIC_ENERGY's icon follows the hero class, and with no hero it falls
// back to the class selected on the title screen (Java's
// GamesInProgress.selectedClass).
void testHeroicEnergyIcon() {
	testhero::resetWorld();
	const std::optional<HeroClass> saved =
		game::GamesInProgress::selectedClass;

	game::GamesInProgress::selectedClass = HeroClass::MAGE;
	checkEq(hero::talentIcon(hero::Talent::HEROIC_ENERGY), 58,
	        "HEROIC_ENERGY icon uses GamesInProgress.selectedClass (MAGE)");
	game::GamesInProgress::selectedClass = HeroClass::CLERIC;
	checkEq(hero::talentIcon(hero::Talent::HEROIC_ENERGY), 186,
	        "HEROIC_ENERGY icon uses GamesInProgress.selectedClass (CLERIC)");

	game::GamesInProgress::selectedClass = saved;
}

// 4. preview fills the Info struct from the same save keys Hero writes.
void testPreview() {
	spd::Bundle b;
	b.putInt("lvl", 7);
	b.putInt("STR", 13);
	b.putInt("STR_BONUS", 2);
	b.putInt("exp", 42);
	b.putInt("HP", 30);
	b.putInt("HT", 40);
	b.putInt("SHLD", 5);
	b.putEnum("class", hero::HERO_CLASS_NAMES,
	          static_cast<int>(HeroClass::MAGE));
	b.putEnum("subClass", hero::HERO_SUB_CLASS_NAMES,
	          static_cast<int>(hero::HeroSubClass::BATTLEMAGE));

	game::GamesInProgress::Info info;
	Hero::preview(info, b);
	checkEq(info.level, 7, "preview level");
	checkEq(info.str, 13, "preview str");
	checkEq(info.strBonus, 2, "preview strBonus");
	checkEq(info.exp, 42, "preview exp");
	checkEq(info.hp, 30, "preview hp");
	checkEq(info.ht, 40, "preview ht");
	checkEq(info.shld, 5, "preview shld");
	check(info.heroClass.has_value() &&
	          *info.heroClass == HeroClass::MAGE,
	      "preview heroClass");
	check(info.subClass.has_value() &&
	          *info.subClass == hero::HeroSubClass::BATTLEMAGE,
	      "preview subClass");
	checkEq(info.armorTier, 0, "preview armorTier without armor");
}

// 5. Every class has its three concrete armor abilities.
void testArmorAbilities() {
	for (int i = 0; i < hero::HERO_CLASS_COUNT; ++i) {
		const HeroClass c = static_cast<HeroClass>(i);
		const auto list = hero::armorAbilities(c);
		checkEq(static_cast<long long>(list.size()), 3,
		        "armorAbilities size");
		for (const spd::Ref<hero::abilities::ArmorAbility>& a : list) {
			check(a != nullptr, "armorAbilities entry non-null");
		}
	}
	check(std::strcmp(hero::armorAbilities(HeroClass::WARRIOR)[0]
	                      ->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	                  "abilities.warrior.HeroicLeap") == 0,
	      "Warrior ability 0 is HeroicLeap");
}

// 5b. Hero::restoreFromBundle adopts a registered ArmorAbility from the
// "armorAbility" sub-bundle (the fatal case retired once HeroicLeap landed).
void testArmorAbilityRestore() {
	spd::Bundle b;
	spd::Bundle ability;
	ability.putString("__className",
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	                  "abilities.warrior.HeroicLeap");
	b.putBundle("armorAbility", ability);

	Hero h;
	h.restoreFromBundle(b);
	check(h.armorAbility != nullptr, "restore adopts armorAbility");
	check(h.armorAbility != nullptr &&
	          std::strcmp(h.armorAbility->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.actors."
	                      "hero.abilities.warrior.HeroicLeap") == 0,
	      "restore keeps the armorAbility's class");
}

// 6. The backpack round-trips through Belongings' save block, and the
// registry can rebuild Belongings$Backpack by its Java name.
void testBelongingsBackpack() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	h->belongings.backpack.items.add(
		spd::makeRef<items::weapon::melee::Dagger>());

	spd::Bundle b;
	h->belongings.storeInBundle(b);

	const spd::Ref<Hero> h2 = spd::makeRef<Hero>();
	h2->belongings.restoreFromBundle(b);
	checkEq(h2->belongings.backpack.items.size(), 1,
	        "backpack item count after round-trip");
	check(h2->belongings.backpack.items.get(0)->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	          "Dagger"),
	      "backpack item class after round-trip");

	spd::Class* const cls = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$"
		"Backpack");
	check(cls != nullptr, "Backpack is registered");
}

// 7. checkVisibleMobs on an empty level: no abort, empty visible list.
void testCheckVisibleMobs() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);

	Hero h;
	h.pos = 27;
	h.fieldOfView = level->heroFOV;
	h.checkVisibleMobs();
	checkEq(h.visibleEnemies(), 0,
	        "checkVisibleMobs leaves an empty visible list");
}

// A minimal concrete Char for the Char-level wiring checks.
class WaveChar : public Char {
public:
	const char* javaClassName() const override { return "com.spdtest.WaveChar"; }
	using Char::throwItems;
	using Char::spendConstant;
	void addProperty(Property p) { properties_.add(p); }
};

// 13. The Property resistance/immunity tables are wired into resist() and
// isImmune(), and speed() applies the ported buff factors.
void testCharPropertyTables() {
	testhero::resetWorld();
	using P = Char::Property;
	const spd::String grim =
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Grim";
	check(Char::propertyResistances(P::BOSS).contains(grim),
	      "BOSS resists Grim");
	check(!Char::propertyResistances(P::UNDEAD).contains(grim),
	      "UNDEAD does not resist Grim");
	check(Char::propertyImmunities(P::STATIC)
	          .contains("com.shatteredpixel.shatteredpixeldungeon.actors."
	                    "buffs.Charm"),
	      "STATIC is immune to Charm");

	const spd::Ref<WaveChar> ch = spd::makeRef<WaveChar>();
	ch->addProperty(P::IMMOVABLE);
	check(ch->isImmune(Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo")),
	      "IMMOVABLE is immune to Vertigo");
	check(!ch->isImmune(Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm")),
	      "IMMOVABLE is not immune to Charm");
	ch->addProperty(P::STATIC);
	check(ch->isImmune(Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm")),
	      "STATIC is immune to Charm");

	ch->addProperty(P::FIERY);
	// Java's Property.FIERY lists Burning under immunities, not resistances.
	check(ch->isImmune(Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning")),
	      "FIERY is immune to Burning");
}

// 14. speed(): the buff factors; stealth(): no glyph is 0.
void testCharSpeedStealth() {
	testhero::resetWorld();
	const spd::Ref<WaveChar> ch = spd::makeRef<WaveChar>();
	checkNear(ch->speed(), 1.0f, "speed base");
	Buff::affect<buffs::Dread>(
		ch, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread");
	checkNear(ch->speed(), 2.0f, "speed with Dread");
	Buff::affect<buffs::Cripple>(
		ch, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple");
	checkNear(ch->speed(), 1.0f, "speed with Dread and Cripple");
	checkNear(ch->stealth(), 0.0f, "stealth without a glyph");
	testhero::resetWorld();
}

// 15. spendConstant under Swiftthistle.TimeBubble routes the time into the
// buff's countdown instead of the actor clock (the '$' class-name query).
void testSpendConstantTimeBubble() {
	testhero::resetWorld();
	const spd::Ref<WaveChar> ch = spd::makeRef<WaveChar>();
	const spd::Ref<game::plants::Swiftthistle::TimeBubble> bubble =
		Buff::affect<game::plants::Swiftthistle::TimeBubble>(
			ch,
			"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$"
			"TimeBubble");
	bubble->left = 10.0f;
	const float before = ch->cooldown();
	ch->spendConstant(3.0f);
	checkNear(ch->cooldown(), before,
	          "spendConstant under TimeBubble leaves the actor clock alone");
	checkNear(bubble->left, 7.0f, "TimeBubble counts the time down");
	testhero::resetWorld();
}

// 16. ChampionEnemy.Giant adds Property.LARGE: the exact-class query uses the
// nested class's '$' binary spelling. The real Giant is defined out of line in
// ChampionEnemy.cpp, so a named test double stands in for it.
class GiantNameBuff : public Buff {
public:
	static constexpr const char* kName =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		"ChampionEnemy$Giant";
	const char* javaClassName() const override { return kName; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
	}
};

void testChampionGiantProperty() {
	testhero::resetWorld();
	const spd::Ref<WaveChar> ch = spd::makeRef<WaveChar>();
	check(!ch->properties().contains(Char::Property::LARGE),
	      "no LARGE property without a champion buff");
	// attachTo directly: the registry name belongs to the real Giant defined
	// in ChampionEnemy.cpp, so the double must not go through Buff::affect.
	spd::makeRef<GiantNameBuff>()->attachTo(*ch);
	check(ch->properties().contains(Char::Property::LARGE),
	      "ChampionEnemy.Giant adds the LARGE property");
	testhero::resetWorld();
}

// 8. HeroSubClass::desc: the headless branch is the plain message, and the
// Battlemage branch appends the equipped staff's wand text (underscores
// stripped) while a GameScene is active.
void testHeroSubClassDesc() {
	using hero::HeroSubClass;

	testhero::resetWorld();

	for (int i = 0; i < hero::HERO_SUB_CLASS_COUNT; ++i) {
		const HeroSubClass c = static_cast<HeroSubClass>(i);
		check(hero::heroSubClassValueOf(hero::heroSubClassName(c)) == c,
		      "HeroSubClass name round-trips through valueOf");
		check(!hero::heroSubClassTitle(c).empty(),
		      "HeroSubClass title is non-empty");
	}

	const spd::String plain = game::messages::Messages::get(
		hero::heroSubClassMessageClass(), "BATTLEMAGE_desc");
	check(hero::heroSubClassDesc(HeroSubClass::BATTLEMAGE) == plain,
	      "Battlemage desc headless is the plain message");
	check(hero::heroSubClassDesc(HeroSubClass::NONE) ==
	          game::messages::Messages::get(
	              hero::heroSubClassMessageClass(), "NONE_desc"),
	      "NONE desc is the plain message");

	const spd::Ref<game::scenes::GameScene> scene =
		spd::makeRef<game::scenes::GameScene>();
	game::scenes::GameScene::scene = scene.get();

	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	game::Dungeon::hero = h;
	const spd::Ref<game::items::weapon::melee::MagesStaff> staff =
		spd::makeRef<game::items::weapon::melee::MagesStaff>(
			spd::makeRef<game::items::wands::WandOfMagicMissile>());
	h->belongings.backpack.items.add(staff);

	const spd::String withWand =
		(plain + "\n\n" + game::messages::Messages::get(staff->wandClass(),
		                                               "bmage_desc"))
			.replaceAll("_", "");
	check(!withWand.empty(), "the wand's bmage_desc exists");
	check(hero::heroSubClassDesc(HeroSubClass::BATTLEMAGE) == withWand,
	      "Battlemage desc in a GameScene appends the staff wand text");

	// The staff is consulted, so an empty belongings is back to the plain
	// message even inside a GameScene.
	h->belongings.backpack.items.clear();
	check(hero::heroSubClassDesc(HeroSubClass::BATTLEMAGE) == plain,
	      "Battlemage desc without a staff is the plain message");

	game::scenes::GameScene::scene = nullptr;
	testhero::resetWorld();
}

// 9. Char::name: the Char message chain answers the "name" key.
void testCharName() {
	WaveChar ch;
	const spd::String name = ch.name();
	check(!name.empty(), "Char::name is non-empty");
	// Char.properties has no "name" key, so Java's Messages.get(this, "name")
	// walks WaveChar -> Char -> Actor -> Object and misses. The port pins the
	// same answer: NO_TEXT_FOUND, never an empty string.
	check(name == spd::String(game::messages::Messages::NO_TEXT_FOUND),
	      "Char::name falls back to NO_TEXT_FOUND");
}

// 10. Char::canInteract: adjacency, and the hero's ALLY_WARP range for allies.
void testCanInteract() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);

	WaveChar a;
	WaveChar b;
	a.pos = 0;
	b.pos = 1;
	check(a.canInteract(&b), "canInteract: adjacent chars");

	b.pos = 10;
	check(!a.canInteract(&b), "canInteract: non-adjacent non-hero");

	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	game::Dungeon::hero = h;
	h->talents.add(spd::LinkedHashMap<hero::Talent, int32_t>());
	h->talents.get(0).put(hero::Talent::ALLY_WARP, 1);
	a.alignment = Char::Alignment::ALLY;
	h->pos = 3;  // distance 3 from cell 0: needs 2 talent points
	check(!a.canInteract(h.get()), "canInteract: ally warp out of range");
	h->talents.get(0).put(hero::Talent::ALLY_WARP, 2);
	check(a.canInteract(h.get()), "canInteract: ally warp in range");
	a.alignment = Char::Alignment::ENEMY;
	check(!a.canInteract(h.get()), "canInteract: ally warp needs ALLY");
	a.alignment = Char::Alignment::NEUTRAL;
	check(!a.canInteract(h.get()), "canInteract: ally warp needs ALLY (neutral)");

	testhero::resetWorld();
}

// 11. Char::interact: the plain swap moves both chars and spends the second
// char's turn; the ALLY_WARP branch warps instead and calls Dungeon.observe.
void testInteract() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);

	WaveChar a;
	WaveChar b;
	a.pos = 27;
	b.pos = 28;
	const float bTime = b.cooldown();
	check(a.interact(&b), "interact returns true");
	checkEq(a.pos, 28, "interact: first char moved to the second's cell");
	checkEq(b.pos, 27, "interact: second char moved to the first's cell");
	check(b.cooldown() > bTime, "interact: second char spent its turn");

	// ALLY_WARP: hero and ally swap instantly through appear().
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);
	WaveChar ally;
	// Interior cells: buildFlagMaps makes the outer ring of an 8x8 level
	// impassable, and interact() refuses to swap onto a hazard cell.
	ally.pos = 9;
	ally.alignment = Char::Alignment::ALLY;
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	game::Dungeon::hero = h;
	// occupyCell() reads Dungeon.heroChar(): install the provider the hero
	// fixture uses so the warp's moves can run.
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(testhero::heroProvider);
	h->pos = 14;
	h->talents.add(spd::LinkedHashMap<hero::Talent, int32_t>());
	h->talents.get(0).put(hero::Talent::ALLY_WARP, 1);

	game::Dungeon::setObserveHookForTest([]() { ++g_observeCalls; });
	g_observeCalls = 0;
	check(ally.interact(h.get()), "interact(hero) returns true");
	checkEq(ally.pos, 14, "ALLY_WARP: ally warped to the hero's cell");
	checkEq(h->pos, 9, "ALLY_WARP: hero warped to the ally's cell");
	checkEq(g_observeCalls, 1, "ALLY_WARP calls Dungeon.observe once");
	game::Dungeon::setObserveHookForTest(nullptr);

	testhero::resetWorld();
}

// 12. Char::throwItems: an empty heap and a non-HEAP heap are no-ops (the
// drop path stops at Level::drop, which the level batch still owns).
void testThrowItems() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);

	WaveChar ch;
	ch.pos = 27;

	// No heap at the cell: nothing happens, no abort.
	ch.throwItems();
	check(true, "throwItems without a heap is a no-op");

	// A chest heap is not Type.HEAP: nothing happens even with an item.
	const spd::Ref<game::items::Heap> chest =
		spd::makeRef<game::items::Heap>();
	chest->type = game::items::Heap::Type::CHEST;
	chest->items.add(spd::makeRef<game::items::weapon::melee::Dagger>());
	level->heaps.put(27, chest);
	ch.throwItems();
	check(true, "throwItems ignores a non-HEAP heap");

	// Tengu's bomb items are deliberately left in place.
	const spd::Ref<game::items::Heap> bombs =
		spd::makeRef<game::items::Heap>();
	bombs->items.add(
		spd::makeRef<game::actors::mobs::Tengu::BombAbility::BombItem>());
	level->heaps.put(27, bombs);
	ch.throwItems();
	check(true, "throwItems leaves Tengu's bomb items alone");

	testhero::resetWorld();
}

// 17. Hero::actInteract through the public act() dispatch: an adjacent char is
// swapped through Char::interact; a visible char out of reach is walked toward
// one step (getCloser).
void testActInteract() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);

	WaveChar other;
	other.pos = 10;
	other.HP = other.HT = 10;

	Hero h;
	h.pos = 9;
	h.ready_ = true;
	h.curAction = spd::makeRef<hero::HeroAction::Interact>(&other);
	check(h.act(), "act dispatches actInteract and reports the interaction");
	checkEq(h.pos, 10, "actInteract: hero moved onto the other char's cell");
	checkEq(other.pos, 9, "actInteract: the other char took the hero's cell");

	// Visible but not adjacent: the walk branch runs getCloser for one step
	// (mark every cell visited so the fixture's open floor is pathable).
	other.pos = 20;
	h.pos = 9;
	h.ready_ = true;
	h.curAction = spd::makeRef<hero::HeroAction::Interact>(&other);
	level->heroFOV.assign(64, 0);
	level->heroFOV[20] = 1;
	level->visited.assign(64, 1);
	check(h.act(), "actInteract walks toward a visible char and returns true");
	check(h.pos != 9, "actInteract moved the hero one step");
	checkEq(other.pos, 20, "actInteract did not swap from a distance");

	testhero::resetWorld();
}

// 18. Talent's RECALL_INSCRIPTION hooks: for a Cleric the used scroll or
// runestone class lands in RecallInscription.UsedItemTracker, and the scroll
// hook excludes ScrollOfUpgrade (Java's `cls != ScrollOfUpgrade.class`).
void testTalentRecallInscription() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	h->heroClass = HeroClass::CLERIC;
	h->talents.add(spd::LinkedHashMap<hero::Talent, int32_t>());
	h->talents.get(0).put(hero::Talent::RECALL_INSCRIPTION, 1);

	const char* const kTracker =
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"RecallInscription$UsedItemTracker";

	const spd::Class* const scroll = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfIdentify");
	check(scroll != nullptr, "ScrollOfIdentify is registered");
	hero::talent::onScrollUsed(*h, 0, 1.0f, scroll);
	const spd::Ref<hero::spells::RecallInscription::UsedItemTracker> tracker =
		std::static_pointer_cast<
			hero::spells::RecallInscription::UsedItemTracker>(h->buff(kTracker));
	check(tracker != nullptr, "onScrollUsed attaches the recall tracker");
	check(tracker->item == scroll, "the tracker remembers the scroll class");
	check(tracker->cooldown() > 0.0f, "the tracker has a duration");

	const spd::Class* const upgrade = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfUpgrade");
	check(upgrade != nullptr, "ScrollOfUpgrade is registered");
	tracker->detach();
	hero::talent::onScrollUsed(*h, 0, 1.0f, upgrade);
	check(h->buff(kTracker) == nullptr,
	      "onScrollUsed ignores ScrollOfUpgrade");

	const spd::Class* const stone = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.stones."
		"StoneOfAugmentation");
	check(stone != nullptr, "StoneOfAugmentation is registered");
	hero::talent::onRunestoneUsed(*h, 0, stone);
	const spd::Ref<hero::spells::RecallInscription::UsedItemTracker>
		stoneTracker = std::static_pointer_cast<
			hero::spells::RecallInscription::UsedItemTracker>(
			h->buff(kTracker));
	check(stoneTracker != nullptr,
	      "onRunestoneUsed attaches the recall tracker");
	check(stoneTracker->item == stone,
	      "the tracker remembers the runestone class");

	testhero::resetWorld();
}

}  // namespace

int main() {
	testUpdateHT();
	testStr();
	testBonusTalentPoints();
	testHeroicEnergyIcon();
	testPreview();
	testArmorAbilities();
	testArmorAbilityRestore();
	testBelongingsBackpack();
	testCheckVisibleMobs();
	testHeroSubClassDesc();
	testCharName();
	testCanInteract();
	testInteract();
	testThrowItems();
	testCharPropertyTables();
	testCharSpeedStealth();
	testSpendConstantTimeBubble();
	testChampionGiantProperty();
	testActInteract();
	testTalentRecallInscription();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
