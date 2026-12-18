// Tests for the Wave 32A buff batch: AscensionChallenge, Berserk,
// ChampionEnemy (with its six champion variants), Combo (with ParryTracker/
// RiposteTracker), GravityChaosTracker, HeroDisguise, Momentum, MonkEnergy
// (with its MonkAbility tracker buffs), Preparation, PrismaticGuard,
// RevealedArea, SnipersMark and SuperNovaTracker (with NovaBombImmune).
//
// WHAT THIS PINS
//   1. Registry identity: all 28 JVM binary names (13 buffs + 15 nested
//      classes) resolve through spd::newInstance and round-trip through
//      javaClassName().
//   2. isInstanceOf chains: every nested class answers for itself, its
//      enclosing/base class and Buff/FlavourBuff.
//   3. Java buff type/icon where representable: ChampionEnemy CORRUPT,
//      Combo COMBO(17), GravityChaosTracker VERTIGO, PrismaticGuard ARMOR,
//      RevealedArea MIND_VISION, SnipersMark MARK(27), HeroDisguise
//      DISGUISE(71); and the NONE results documented for the icons
//      ui/BuffIndicator.h does not carry (AscensionChallenge AMULET, Berserk
//      BERSERK, MonkEnergy MONK_ENERGY -- still unported constants, so the
//      NONE sentinel checks stay meaningful).
//   4. AscensionChallenge: the modifier table by exact name (Rat 10, a Rat
//      subclass 10, Elemental$NewbornFireElemental 1.67, Senior 1.5, an
//      unboosted mob 1), the AscensionBuffBlocker bypass, hero-speed
//      halving/cap, pacifist flag, stack decay on a kill (1 for a Rat, 0.5
//      for a Ghoul) and the corruption-resist values (13/7/10).
//   5. Berserk: POSITIVE, never detaching at zero, lowest shield priority,
//      base shield 8/24, max shield 24, the power gain from damage and the
//      "state"/"power"/"power_buffer" bundle keys.
//   6. ChampionEnemy: base factors 1 and the AllyBuff immunity; each champion
//      variant's factor (Blazing/Projecting 1.25, AntiMagic 0.5, Giant 0.25,
//      Blessed 4, Growing >1 and growing); rollForChampion attaching exactly
//      one champion when challenged.
//   7. Combo: the move tables and names, the count/time bundle, the
//      highest-move/canUseMove thresholds, ParryTracker cancelling the Combo
//      only when it did not parry, RiposteTracker's no-Combo act.
//   8. GravityChaosTracker: BUFF_PRIO-10, left in [30,70], the
//      "left"/"positive_only" round-trip and desc.
//   9. HeroDisguise: announced, icon DISGUISE(71), no disguise by default and
//      the "class" enum round-trip.
//  10. Momentum: HERO_PRIO+1, one stack per gain, freerun speed 2x, evasion
//      heroLvl/2, the fade/text and "stacks"/"freerun_turns"/"freerun_CD".
//  11. MonkEnergy: cap 10/20 by level, the empowerment threshold and its
//      Monastic Vigor scaling, the five abilities' costs/order/usable gate,
//      ability spending, the Combined Energy tracker grant, gainEnergy's
//      1/0.5 rewards and the tracker-deferred cap, the "energy"/"cooldown"
//      bundle, icon text/fade, FocusBuff (MIND_VISION) and MeditateResistance
//      (HERO_PRIO+1).
//  12. Preparation: BUFF_PRIO-1, the four AttackLevel tables (turns,
//      damage rolls, damage bonus, blink ranges), attackLevel from the
//      "turnsInvis" bundle, canKO at LVL_1, indicatorColor.
//  13. PrismaticGuard: ARMOR icon, maxHP 10+floor(2.5*lvl), set() resetting
//      power, isEmpowered from "power_turns", the HP fade/text and bundle.
//  14. RevealedArea: MIND_VISION, the Seer Shot fade, desc, detach and the
//      "branch"/"depth"/"pos" round-trip.
//  15. SnipersMark: DURATION 4, the MARK(27) icon, buffObject, the
//      "object"/"bonus" bundle and the 0x444444 action tint.
//  16. SuperNovaTracker: depth/branch captured at construction, the five save
//      keys, and NovaBombImmune's ConjuredBomb immunity.
//
// Plain checks and a nonzero exit, like every suite here: no gtest.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_math.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Berserk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Combo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GravityChaosTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PrismaticGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/RevealedArea.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SnipersMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SuperNovaTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RipperDemon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace levels = game::levels;
namespace ui = game::ui;

using game::Dungeon;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkInt(int32_t got, int32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// -- names ------------------------------------------------------------------

constexpr const char* kAscension =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
constexpr const char* kAscensionBlocker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge$AscensionBuffBlocker";
constexpr const char* kBerserk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
constexpr const char* kChampion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";
constexpr const char* kChampionBlazing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Blazing";
constexpr const char* kChampionProjecting =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Projecting";
constexpr const char* kChampionAntiMagic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$AntiMagic";
constexpr const char* kChampionGiant =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Giant";
constexpr const char* kChampionBlessed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Blessed";
constexpr const char* kChampionGrowing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Growing";
constexpr const char* kCombo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";
constexpr const char* kComboParry =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"Combo$ParryTracker";
constexpr const char* kComboRiposte =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"Combo$RiposteTracker";
constexpr const char* kGravity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"GravityChaosTracker";
constexpr const char* kDisguise =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HeroDisguise";
constexpr const char* kMomentum =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";
constexpr const char* kMonkEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";
constexpr const char* kMonkUnarmed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$UnarmedAbilityTracker";
constexpr const char* kMonkFlurryEmpower =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$FlurryEmpowerTracker";
constexpr const char* kMonkFlurryCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$FlurryCooldownTracker";
constexpr const char* kMonkFocusBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$Focus$FocusBuff";
constexpr const char* kMonkMeditateResistance =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$Meditate$MeditateResistance";
constexpr const char* kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
constexpr const char* kPrismatic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard";
constexpr const char* kRevealed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea";
constexpr const char* kSnipersMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark";
constexpr const char* kSuperNova =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SuperNovaTracker";
constexpr const char* kNovaBombImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"SuperNovaTracker$NovaBombImmune";

constexpr const char* kBuffBase =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
constexpr const char* kFlavourBase =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
constexpr const char* kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
constexpr const char* kConjuredBomb =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$ConjuredBomb";
constexpr const char* kCombinedEnergyTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedEnergyAbilityTracker";

// -- world fixtures ---------------------------------------------------------

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::depth = 0;
	Dungeon::branch = 0;
	Dungeon::challenges = 0;
	Dungeon::mobsToChampion = 0.0f;
	game::Statistics::highestAscent = 0;
}

// A 10x10 open floor: interior cells are x,y in [1..8].
std::shared_ptr<levels::BuffTestLevel> makeOpenLevel() {
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(10, 10);
	for (size_t i = 0; i < level->map.size(); ++i) {
		level->map[i] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	return level;
}

int cell10(int x, int y) {
	return y * 10 + x;
}

std::shared_ptr<actors::BuffTestChar> makeChar(int x, int y, int32_t hp,
                                               int32_t ht) {
	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = hp;
	ch->HT = ht;
	ch->pos = cell10(x, y);
	return ch;
}

std::shared_ptr<hero_ns::Hero> makeHero(int x, int y) {
	const auto hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = cell10(x, y);
	return hero;
}

// Dungeon.hero is a Ref<Hero>, but some Char code (isImmune -> glyphLevel)
// only sees the hero through Dungeon::heroChar(). Installing a hero therefore
// also installs the Char-level provider, and HeroScope clears BOTH on exit so
// a later test never sees a stale hero (resetWorld() clears them too).
actors::Char* providedHeroChar() {
	return Dungeon::hero.get();
}

class HeroScope {
public:
	explicit HeroScope(const std::shared_ptr<hero_ns::Hero>& hero) {
		Dungeon::hero = hero;
		Dungeon::setHeroCharProvider(&providedHeroChar);
	}
	~HeroScope() {
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::hero = nullptr;
	}
	HeroScope(const HeroScope&) = delete;
	HeroScope& operator=(const HeroScope&) = delete;
};

// A Char whose JVM name the test chooses: the AscensionChallenge modifier
// table is keyed on exact names, so this pins its entries without needing the
// real (sometimes unported) mob classes.
class NamedChar : public actors::Char {
public:
	explicit NamedChar(const char* name) : name_(name) {}
	bool act() override { return false; }
	const char* javaClassName() const override { return name_; }
	void setName(const char* name) { name_ = name; }

private:
	const char* name_;
};

void giveTalent(hero_ns::Hero& hero, hero_ns::Talent talent, int32_t points) {
	spd::LinkedHashMap<hero_ns::Talent, int32_t> tier;
	tier.put(talent, points);
	hero.talents.add(tier);
}

// -- 1/2: registry and identity ---------------------------------------------

void testRegistry() {
	resetWorld();
	static const char* const kNames[] = {
		kAscension,          kAscensionBlocker,      kBerserk,
		kChampion,           kChampionBlazing,       kChampionProjecting,
		kChampionAntiMagic,  kChampionGiant,         kChampionBlessed,
		kChampionGrowing,    kCombo,                 kComboParry,
		kComboRiposte,       kGravity,               kDisguise,
		kMomentum,           kMonkEnergy,            kMonkUnarmed,
		kMonkFlurryEmpower,  kMonkFlurryCooldown,    kMonkFocusBuff,
		kMonkMeditateResistance, kPreparation,       kPrismatic,
		kRevealed,           kSnipersMark,           kSuperNova,
		kNovaBombImmune,
	};
	for (const char* name : kNames) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "the registry constructs every Wave 32A class");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testInstanceOfChains() {
	resetWorld();
	{
		const auto b = std::make_shared<buffs::AscensionChallenge>();
		check(b->isInstanceOf(kAscension), "AscensionChallenge is itself");
		check(b->isInstanceOf(kBuffBase), "AscensionChallenge is a Buff");
		const auto blocker =
			std::make_shared<buffs::AscensionChallenge::AscensionBuffBlocker>();
		check(blocker->isInstanceOf(kAscensionBlocker),
		      "AscensionBuffBlocker is itself");
		check(blocker->isInstanceOf(kBuffBase),
		      "AscensionBuffBlocker is a Buff");
		check(!blocker->isInstanceOf(kAscension),
		      "AscensionBuffBlocker is not an AscensionChallenge");
	}
	{
		const auto b = std::make_shared<buffs::Combo>();
		check(b->isInstanceOf(kCombo), "Combo is itself");
		check(b->isInstanceOf(kBuffBase), "Combo is a Buff");
		const auto parry = std::make_shared<buffs::Combo::ParryTracker>();
		check(parry->isInstanceOf(kComboParry), "ParryTracker is itself");
		check(parry->isInstanceOf(kFlavourBase),
		      "ParryTracker is a FlavourBuff");
		const auto riposte = std::make_shared<buffs::Combo::RiposteTracker>();
		check(riposte->isInstanceOf(kComboRiposte),
		      "RiposteTracker is itself");
		check(riposte->isInstanceOf(kBuffBase),
		      "RiposteTracker is a Buff");
	}
	{
		const auto b = std::make_shared<buffs::MonkEnergy>();
		check(b->isInstanceOf(kMonkEnergy), "MonkEnergy is itself");
		check(b->isInstanceOf(kBuffBase), "MonkEnergy is a Buff");
		const auto unarmed = std::make_shared<
			buffs::MonkEnergy::MonkAbility::UnarmedAbilityTracker>();
		check(unarmed->isInstanceOf(kMonkUnarmed), "UnarmedAbilityTracker is itself");
		check(unarmed->isInstanceOf(kFlavourBase),
		      "UnarmedAbilityTracker is a FlavourBuff");
		const auto focus =
			std::make_shared<buffs::MonkEnergy::MonkAbility::Focus::FocusBuff>();
		check(focus->isInstanceOf(kMonkFocusBuff), "FocusBuff is itself");
		check(focus->isInstanceOf(kBuffBase), "FocusBuff is a Buff");
		const auto meditate = std::make_shared<
			buffs::MonkEnergy::MonkAbility::Meditate::MeditateResistance>();
		check(meditate->isInstanceOf(kMonkMeditateResistance),
		      "MeditateResistance is itself");
		check(meditate->isInstanceOf(kFlavourBase),
		      "MeditateResistance is a FlavourBuff");
	}
	{
		const auto immune =
			std::make_shared<buffs::SuperNovaTracker::NovaBombImmune>();
		check(immune->isInstanceOf(kNovaBombImmune),
		      "NovaBombImmune is itself");
		check(immune->isInstanceOf(kFlavourBase),
		      "NovaBombImmune is a FlavourBuff");
	}
}

// -- AscensionChallenge -----------------------------------------------------

void testAscensionChallenge() {
	resetWorld();
	Dungeon::level = makeOpenLevel();

	const auto chal = std::make_shared<buffs::AscensionChallenge>();
	check(chal->type == buffs::Buff::buffType::NEUTRAL,
	      "AscensionChallenge keeps Java's default NEUTRAL type");
	check(chal->revivePersists, "AscensionChallenge persists through revive");
	checkInt(chal->icon(), ui::BuffIndicator::NONE,
	         "AMULET is not a ported BuffIndicator constant, so NONE");
	check(!chal->desc().isEmpty(), "desc has text");

	const auto named = std::make_shared<NamedChar>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 1.0f,
	          "without a hero the stat modifier is 1");

	HeroScope heroScope(makeHero(4, 4));
	checkNear(buffs::AscensionChallenge::statModifier(*named), 1.0f,
	          "a hero without the challenge gives 1");

	const auto onHero = std::make_shared<buffs::AscensionChallenge>();
	check(onHero->attachTo(*Dungeon::hero), "AscensionChallenge attaches");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 10.0f,
	          "Rat contributes 10");

	named->setName(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 10.0f,
	          "a Java Rat subclass shares Rat's factor");

	named->setName("com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	               "Elemental$NewbornFireElemental");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 1.67f,
	          "a transitive Elemental subclass keeps 1.67");

	named->setName(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 1.5f,
	          "Senior shares Monk's 1.5");

	named->setName(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 1.0f,
	          "an unboosted mob gives 1");

	const auto blocker =
		std::make_shared<buffs::AscensionChallenge::AscensionBuffBlocker>();
	check(blocker->attachTo(*named), "the blocker attaches");
	checkNear(buffs::AscensionChallenge::statModifier(*named), 1.0f,
	          "AscensionBuffBlocker exempts the char");
	blocker->detach();

	// Stacks come from the bundle, the only public window into the field.
	spd::Bundle eight;
	eight.putFloat(buffs::AscensionChallenge::STACKS, 8.0f);
	eight.putFloat(buffs::AscensionChallenge::DAMAGE, 0.0f);
	eight.putBool(buffs::AscensionChallenge::STACKS_LOWERED, false);
	onHero->restoreFromBundle(eight);

	checkNear(buffs::AscensionChallenge::modifyHeroSpeed(2.0f), 1.0f,
	          "at 6+ stacks hero speed is capped at 1");
	checkNear(buffs::AscensionChallenge::modifyHeroSpeed(0.5f), 0.25f,
	          "below the cap it is halved");
	check(buffs::AscensionChallenge::qualifiedForPacifist(),
	      "no kill yet -> pacifist eligible");

	const auto rat = spd::makeRef<actors::mobs::Rat>();
	rat->pos = cell10(8, 8);
	checkNear(buffs::AscensionChallenge::enemySpeedModifier(*rat), 2.0f,
	          "a non-hunting enemy doubles at 4+ stacks");
	rat->state = rat->HUNTING;
	checkNear(buffs::AscensionChallenge::enemySpeedModifier(*rat), 1.0f,
	          "a hunting enemy keeps normal speed");
	rat->state = rat->WANDERING;

	checkInt(buffs::AscensionChallenge::ascensionCorruptResist(*rat), 13,
	         "a boosted rat resists like an eye");
	const auto ghoul = spd::makeRef<actors::mobs::Ghoul>();
	checkInt(buffs::AscensionChallenge::ascensionCorruptResist(*ghoul), 7,
	         "a ghoul resists 7");
	const auto demon = spd::makeRef<actors::mobs::RipperDemon>();
	checkInt(buffs::AscensionChallenge::ascensionCorruptResist(*demon), 10,
	         "a ripper demon resists 10");

	// One stack per kill; a Ghoul counts half.
	buffs::AscensionChallenge::processEnemyKill(*rat);
	spd::Bundle after;
	onHero->storeInBundle(after);
	checkNear(after.getFloat(buffs::AscensionChallenge::STACKS), 7.0f,
	          "one stack per normal kill");
	check(after.getBoolean(buffs::AscensionChallenge::STACKS_LOWERED),
	      "the first kill lowers the pacifist flag");
	check(!buffs::AscensionChallenge::qualifiedForPacifist(),
	      "after a kill the pacifist flag is gone");
	buffs::AscensionChallenge::processEnemyKill(*ghoul);
	spd::Bundle after2;
	onHero->storeInBundle(after2);
	checkNear(after2.getFloat(buffs::AscensionChallenge::STACKS), 6.5f,
	          "a ghoul costs half a stack");

	// act(): at 8 stacks the hero takes 1 damage on the first turn.
	spd::Bundle eightAgain;
	eightAgain.putFloat(buffs::AscensionChallenge::STACKS, 8.0f);
	onHero->restoreFromBundle(eightAgain);
	Dungeon::hero->HP = 20;
	check(onHero->act(), "AscensionChallenge act returns true");
	checkInt(Dungeon::hero->HP, 19, "8 stacks deal 1 damage on the first act");
	checkInt(buffs::AscensionChallenge::ascensionCorruptResist(*rat), 13,
	         "the rat still resists 13 while the challenge is on");
}

// -- Berserk ----------------------------------------------------------------

void testBerserk() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));
	Dungeon::hero->HP = 100;
	Dungeon::hero->HT = 100;

	const auto b = std::make_shared<buffs::Berserk>();
	check(b->attachTo(*Dungeon::hero), "Berserk attaches");
	check(b->type == buffs::Buff::buffType::POSITIVE, "Berserk is POSITIVE");
	check(!b->revivePersists, "Berserk does not persist through revive");
	checkInt(b->icon(), ui::BuffIndicator::NONE,
	         "BERSERK is not a ported BuffIndicator constant");

	checkNear(b->damageFactor(10.0f), 10.0f, "no power -> no damage bonus");
	checkNear(b->enchantFactor(0.1f), 0.1f, "no talent -> no enchant bonus");
	checkInt(b->maxShieldBoost(), 24, "base max shield is 8*3");
	checkInt(b->currentShieldBoost(), 8, "full HP -> base shield");
	Dungeon::hero->HP = 0;
	checkInt(b->currentShieldBoost(), 24, "0 HP -> 3x shield");
	Dungeon::hero->HP = 100;

	b->damage(50);
	checkInt(b->powerLossBuffer, 3, "a hit arms the power-loss buffer");
	// 50/100/4 = 0.125 power -> 1 + 0.125/2 = 1.0625x.
	checkNear(b->damageFactor(10.0f), 10.625f, "power boosts damage");
	check(!b->berserking(), "not berserking at full HP");

	spd::Bundle saved;
	b->storeInBundle(saved);
	checkNear(saved.getFloat("power"), 0.125f, "power is saved");
	checkInt(saved.getInt("power_buffer"), 3, "power_buffer is saved");

	const auto b2 = std::make_shared<buffs::Berserk>();
	b2->attachTo(*Dungeon::hero);
	b2->restoreFromBundle(saved);
	checkNear(b2->damageFactor(10.0f), 10.625f, "power round-trips");
}

// -- ChampionEnemy ----------------------------------------------------------

void testChampionEnemy() {
	resetWorld();
	Dungeon::level = makeOpenLevel();

	const auto base = std::make_shared<buffs::ChampionEnemy>();
	check(base->type == buffs::Buff::buffType::POSITIVE,
	      "ChampionEnemy is POSITIVE");
	check(base->revivePersists, "ChampionEnemy persists through revive");
	checkInt(base->icon(), ui::BuffIndicator::CORRUPT,
	         "ChampionEnemy uses the CORRUPT icon");
	checkNear(base->meleeDamageFactor(), 1.0f, "base melee factor 1");
	checkNear(base->damageTakenFactor(), 1.0f, "base damage-taken factor 1");
	checkNear(base->evasionAndAccuracyFactor(), 1.0f,
	          "base evasion/accuracy factor 1");
	check(base->immunities().contains(spd::String(kAllyBuff)),
	      "ChampionEnemy is immune to AllyBuff");

	{
		spd::Bundlable* const raw = spd::newInstance(kChampionBlazing);
		check(raw != nullptr, "Blazing constructs");
		if (raw != nullptr) {
			auto* const v = static_cast<buffs::ChampionEnemy*>(raw);
			check(v->isInstanceOf(kChampion),
			      "Blazing is a ChampionEnemy");
			checkNear(v->meleeDamageFactor(), 1.25f,
			          "Blazing melee factor is 1.25");
			delete raw;
		}
	}
	{
		spd::Bundlable* const raw = spd::newInstance(kChampionProjecting);
		check(raw != nullptr, "Projecting constructs");
		if (raw != nullptr) {
			auto* const v = static_cast<buffs::ChampionEnemy*>(raw);
			checkNear(v->meleeDamageFactor(), 1.25f,
			          "Projecting melee factor is 1.25");
			delete raw;
		}
	}
	{
		spd::Bundlable* const raw = spd::newInstance(kChampionAntiMagic);
		check(raw != nullptr, "AntiMagic constructs");
		if (raw != nullptr) {
			auto* const v = static_cast<buffs::ChampionEnemy*>(raw);
			checkNear(v->damageTakenFactor(), 0.5f,
			          "AntiMagic halves damage taken");
			delete raw;
		}
	}
	{
		spd::Bundlable* const raw = spd::newInstance(kChampionGiant);
		check(raw != nullptr, "Giant constructs");
		if (raw != nullptr) {
			auto* const v = static_cast<buffs::ChampionEnemy*>(raw);
			checkNear(v->damageTakenFactor(), 0.25f,
			          "Giant takes a quarter damage");
			delete raw;
		}
	}
	{
		spd::Bundlable* const raw = spd::newInstance(kChampionBlessed);
		check(raw != nullptr, "Blessed constructs");
		if (raw != nullptr) {
			auto* const v = static_cast<buffs::ChampionEnemy*>(raw);
			checkNear(v->evasionAndAccuracyFactor(), 4.0f,
			          "Blessed quadruples evasion/accuracy");
			delete raw;
		}
	}
	{
		spd::Bundlable* const raw = spd::newInstance(kChampionGrowing);
		check(raw != nullptr, "Growing constructs");
		if (raw != nullptr) {
			auto* const v = static_cast<buffs::ChampionEnemy*>(raw);
			checkNear(v->meleeDamageFactor(), 1.19f,
			          "Growing starts at 1.19x");
			v->act();
			check(v->meleeDamageFactor() > 1.19f,
			      "Growing grows every turn");
			spd::Bundle saved;
			v->storeInBundle(saved);
			check(saved.getFloat("multiplier") > 1.19f,
			      "Growing saves its multiplier");
			delete raw;
		}
	}

	// rollForChampion: with the challenge on and no champions left to place,
	// exactly one champion is attached.
	HeroScope heroScope(makeHero(4, 4));
	Dungeon::depth = 10;
	Dungeon::challenges = game::Challenges::CHAMPION_ENEMIES;
	Dungeon::mobsToChampion = 0.0f;
	const auto mob = spd::makeRef<actors::mobs::Rat>();
	mob->pos = cell10(6, 6);
	buffs::ChampionEnemy::rollForChampion(*mob);
	int championCount = 0;
	for (const spd::Ref<buffs::Buff>& b : mob->buffs()) {
		if (b->isInstanceOf(kChampion)) {
			++championCount;
		}
	}
	checkInt(championCount, 1, "rollForChampion attaches exactly one champion");
	check(Dungeon::mobsToChampion > 6.0f,
	      "rollForChampion refills the champion counter");
}

// -- Combo ------------------------------------------------------------------

void testCombo() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));

	const auto c = std::make_shared<buffs::Combo>();
	check(c->attachTo(*Dungeon::hero), "Combo attaches");
	check(c->type == buffs::Buff::buffType::POSITIVE, "Combo is POSITIVE");
	checkInt(c->icon(), ui::BuffIndicator::COMBO, "Combo uses the COMBO icon");
	checkInt(c->indicatorColor(), 0xDFDFDF,
	         "with no move yet the action tint is Java's 0xDFDFDF");
	check(!c->actionName().isEmpty(), "actionName has text");

	checkInt(buffs::Combo::comboReq(buffs::Combo::ComboMove::CLOBBER), 2,
	         "Clobber needs 2");
	checkInt(buffs::Combo::comboReq(buffs::Combo::ComboMove::FURY), 10,
	         "Fury needs 10");
	checkInt(buffs::Combo::tintColor(buffs::Combo::ComboMove::CLOBBER),
	         0x00FF00, "Clobber tints green");
	checkStr(buffs::Combo::COMBO_MOVE_NAMES[4], "FURY",
	         "the enum name table is Java's");

	checkInt(c->getComboCount(), 0, "a fresh Combo has no hits");
	check(!c->canUseMove(buffs::Combo::ComboMove::CLOBBER),
	      "no move is usable at 0");
	check(!c->getHighestMove().has_value(), "no highest move at 0");

	spd::Bundle ten;
	ten.putInt("count", 10);
	ten.putFloat("combotime", 7.0f);
	ten.putFloat("initialComboTime", 5.0f);
	ten.putBool("clobber_used", false);
	ten.putBool("parry_used", false);
	c->restoreFromBundle(ten);
	checkInt(c->getComboCount(), 10, "count round-trips");
	check(c->canUseMove(buffs::Combo::ComboMove::FURY), "Fury usable at 10");
	check(c->getHighestMove().has_value() &&
	          *c->getHighestMove() == buffs::Combo::ComboMove::FURY,
	      "the highest move at 10 is Fury");
	checkStr(c->iconTextDisplay(), "7", "the icon text is the combo time");
	c->addTime(2.0f);
	checkStr(c->iconTextDisplay(), "9", "addTime raises the timer");

	spd::Bundle saved;
	c->storeInBundle(saved);
	checkInt(saved.getInt("count"), 10, "count is saved");

	// ParryTracker: an unparried detach cancels the Combo...
	{
		const auto parry = std::make_shared<buffs::Combo::ParryTracker>();
		check(parry->attachTo(*Dungeon::hero), "ParryTracker attaches");
		check(Dungeon::hero->buff(kCombo) != nullptr, "the Combo is there");
		parry->detach();
		check(Dungeon::hero->buff(kCombo) == nullptr,
		      "an unparried ParryTracker cancels the Combo");
	}
	// ...a parried one keeps it.
	{
		const auto c2 = std::make_shared<buffs::Combo>();
		c2->attachTo(*Dungeon::hero);
		const auto parry = std::make_shared<buffs::Combo::ParryTracker>();
		parry->attachTo(*Dungeon::hero);
		parry->parried = true;
		parry->detach();
		check(Dungeon::hero->buff(kCombo) != nullptr,
		      "a parried ParryTracker keeps the Combo");
		Dungeon::hero->buff(kCombo)->detach();
	}

	// RiposteTracker with no Combo detaches and continues.
	{
		const auto riposte =
			std::make_shared<buffs::Combo::RiposteTracker>();
		check(riposte->attachTo(*Dungeon::hero), "RiposteTracker attaches");
		check(riposte->act(), "with no Combo it returns true");
		check(Dungeon::hero->buff(kComboRiposte) == nullptr,
		      "and detaches itself");
	}
}

// -- GravityChaosTracker ----------------------------------------------------

void testGravityChaosTracker() {
	resetWorld();
	Dungeon::level = makeOpenLevel();

	const auto g = std::make_shared<buffs::GravityChaosTracker>();
	checkInt(g->actPriority(), actors::Actor::BUFF_PRIO - 10,
	         "GravityChaosTracker acts after other buffs");
	check(g->left >= 30 && g->left <= 70,
	      "left starts in Random.NormalIntRange(30, 70)");
	check(!g->positiveOnly, "positiveOnly defaults to false");
	checkInt(g->icon(), ui::BuffIndicator::VERTIGO,
	         "GravityChaosTracker uses the VERTIGO icon");
	check(!g->desc().isEmpty(), "desc has text");

	spd::Bundle saved;
	g->storeInBundle(saved);
	checkInt(saved.getInt("left"), g->left, "left is saved");
	check(!saved.getBoolean("positive_only"), "positive_only is saved");

	spd::Bundle restored;
	restored.putInt("left", 12);
	restored.putBool("positive_only", true);
	const auto g2 = std::make_shared<buffs::GravityChaosTracker>();
	g2->restoreFromBundle(restored);
	checkInt(g2->left, 12, "left round-trips");
	check(g2->positiveOnly, "positive_only round-trips");
}

// -- HeroDisguise -----------------------------------------------------------

void testHeroDisguise() {
	resetWorld();
	const auto d = std::make_shared<buffs::HeroDisguise>();
	check(d->announced, "HeroDisguise is announced");
	check(d->type == buffs::Buff::buffType::NEUTRAL,
	      "HeroDisguise keeps Java's default NEUTRAL type");
	// DISGUISE is ported now (Wave 50). The other three NONE checks above
	// (AMULET, BERSERK, MONK_ENERGY) still pin the sentinel for constants
	// ui/BuffIndicator.h genuinely does not carry.
	checkInt(d->icon(), ui::BuffIndicator::DISGUISE,
	         "HeroDisguise uses the ported DISGUISE icon");
	checkInt(ui::BuffIndicator::DISGUISE, 71, "DISGUISE keeps Java's value");
	check(ui::BuffIndicator::DISGUISE != ui::BuffIndicator::NONE,
	      "DISGUISE is a real icon, not the NONE sentinel");
	check(!d->getDisguise().has_value(), "no disguise by default");
	checkNear(buffs::HeroDisguise::DURATION, 1000.0f,
	          "HeroDisguise.DURATION is 1000");

	spd::Bundle saved;
	saved.putEnum("class",
	              hero_ns::heroClassName(hero_ns::HeroClass::CLERIC));
	d->restoreFromBundle(saved);
	check(d->getDisguise().has_value() &&
	          *d->getDisguise() == hero_ns::HeroClass::CLERIC,
	      "the disguise class round-trips");

	spd::Bundle out;
	d->storeInBundle(out);
	checkInt(out.getEnum("class", hero_ns::HERO_CLASS_NAMES,
	                     hero_ns::HERO_CLASS_COUNT),
	         static_cast<int>(hero_ns::HeroClass::CLERIC),
	         "store writes the enum name");
}

// -- Momentum ---------------------------------------------------------------

void testMomentum() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));

	// The buff rides a plain Char: Hero::speed() refuses while a Momentum is
	// attached (Momentum and HeroSprite are not ported), and gainStack() asks
	// the target for its speed. Dungeon.hero stays installed for heroTalent().
	const auto ch = makeChar(5, 5, 100, 100);
	const auto m = std::make_shared<buffs::Momentum>();
	check(m->attachTo(*ch), "Momentum attaches");
	check(m->type == buffs::Buff::buffType::POSITIVE,
	      "Momentum is POSITIVE");
	checkInt(m->actPriority(), actors::Actor::HERO_PRIO + 1,
	         "Momentum acts just before the hero");
	check(!m->freerunning(), "no freerun yet");
	checkNear(m->speedMultiplier(), 1.0f, "no freerun -> normal speed");
	checkInt(m->evasionBonus(10, 5), 0, "no freerun -> no evasion");
	checkInt(m->indicatorColor(), 0x444444, "the action tint");

	m->gainStack();
	spd::Bundle one;
	m->storeInBundle(one);
	checkInt(one.getInt("stacks"), 1, "gainStack adds one stack");

	spd::Bundle running;
	running.putInt("stacks", 10);
	running.putInt("freerun_turns", 5);
	running.putInt("freerun_CD", 0);
	m->restoreFromBundle(running);
	check(m->freerunning(), "freerun_turns > 0 is freerunning");
	checkNear(m->speedMultiplier(), 2.0f, "freerunning doubles speed");
	checkInt(m->evasionBonus(10, 5), 5,
	         "evasion is heroLvl/2 with no Evasive Armor talent");
	checkStr(m->iconTextDisplay(), "5", "the icon text is the freerun turns");
	checkNear(m->iconFadePercent(), 15.0f / 20.0f,
	          "the freerun fade is (20-turns)/20");

	spd::Bundle cooling;
	cooling.putInt("stacks", 0);
	cooling.putInt("freerun_turns", 0);
	cooling.putInt("freerun_CD", 30);
	m->restoreFromBundle(cooling);
	checkNear(m->iconFadePercent(), 1.0f, "the cooldown fade is cd/30");
	checkStr(m->iconTextDisplay(), "30", "the icon text is the cooldown");
}

// -- MonkEnergy -------------------------------------------------------------

void testMonkEnergy() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));

	const auto me = std::make_shared<buffs::MonkEnergy>();
	check(me->attachTo(*Dungeon::hero), "MonkEnergy attaches");
	check(me->type == buffs::Buff::buffType::POSITIVE,
	      "MonkEnergy is POSITIVE");
	checkInt(me->icon(), ui::BuffIndicator::NONE,
	         "MONK_ENERGY is not a ported BuffIndicator constant");
	checkInt(me->actionIcon(), 0, "HeroIcon is unported, actionIcon is 0");

	checkInt(me->energyCap(), 10, "level 1 cap is 10");
	Dungeon::hero->lvl = 9;
	checkInt(me->energyCap(), 10, "level 9 is still the 10 floor");
	Dungeon::hero->lvl = 20;
	checkInt(me->energyCap(), 15, "level 20 cap is 15");
	Dungeon::hero->lvl = 30;
	checkInt(me->energyCap(), 20, "level 30 cap is 20");
	Dungeon::hero->lvl = 1;

	me->energy = 12.0f;
	check(me->abilitiesEmpowered(*Dungeon::hero),
	      "120% energy empowers abilities");
	me->energy = 10.0f;
	check(!me->abilitiesEmpowered(*Dungeon::hero),
	      "100% energy does not empower without Monastic Vigor");
	giveTalent(*Dungeon::hero, hero_ns::Talent::MONASTIC_VIGOR, 1);
	check(me->abilitiesEmpowered(*Dungeon::hero),
	      "1 Monastic Vigor point lowers the threshold to 100%");

	const spd::ArrayList<buffs::MonkEnergy::MonkAbility*>& abilities =
		buffs::MonkEnergy::MonkAbility::abilities();
	checkInt(abilities.size(), 5, "five monk abilities");
	checkInt(abilities.get(0)->energyCost(), 1, "Flurry costs 1");
	checkInt(abilities.get(1)->energyCost(), 2, "Focus costs 2");
	checkInt(abilities.get(2)->energyCost(), 3, "Dash costs 3");
	checkInt(abilities.get(3)->energyCost(), 4, "DragonKick costs 4");
	checkInt(abilities.get(4)->energyCost(), 5, "Meditate costs 5");
	check(!abilities.get(0)->name().isEmpty(), "an ability has a name");
	check(!abilities.get(1)->desc().isEmpty(), "an ability has a desc");
	check(abilities.get(2)->targetingPrompt().isEmpty() == false,
	      "Dash prompts for a target");
	check(abilities.get(4)->targetingPrompt().isEmpty(),
	      "Meditate has no targeting prompt");

	me->energy = 3.0f;
	check(abilities.get(0)->usable(*me), "3 energy can Flurry");
	check(abilities.get(2)->usable(*me), "3 energy can Dash");
	check(!abilities.get(3)->usable(*me), "3 energy cannot DragonKick");

	me->energy = 5.0f;
	me->abilityUsed(*abilities.get(0));
	checkNear(me->energy, 4.0f, "Flurry spends 1 energy");

	// Combined Energy at 4 points: a >=1-cost ability grants the tracker.
	giveTalent(*Dungeon::hero, hero_ns::Talent::COMBINED_ENERGY, 4);
	me->energy = 5.0f;
	me->abilityUsed(*abilities.get(0));
	const spd::Ref<buffs::Buff> tracker =
		Dungeon::hero->buff(kCombinedEnergyTracker);
	check(tracker != nullptr, "Combined Energy grants its tracker");
	if (tracker != nullptr) {
		auto* const t = static_cast<hero_ns::talent::
		                      CombinedEnergyAbilityTracker*>(tracker.get());
		check(t->monkAbilused, "the tracker records the monk ability");
		t->wepAbilUsed = true;
		me->energy = 5.0f;
		me->abilityUsed(*abilities.get(0));
		checkNear(me->energy, 5.0f,
		          "a second ability consumes the tracker and grants 1");
	}

	// gainEnergy: 1 for a plain mob, half for a Ghoul, cap deferred while an
	// ability is in progress.
	me->energy = 0.0f;
	const auto rat = spd::makeRef<actors::mobs::Rat>();
	me->gainEnergy(*rat);
	checkNear(me->energy, 1.0f, "a plain mob grants 1 energy");
	const auto ghoul = spd::makeRef<actors::mobs::Ghoul>();
	me->energy = 0.0f;
	me->gainEnergy(*ghoul);
	checkNear(me->energy, 0.5f, "a Ghoul grants half energy");
	me->energy = 10.0f;
	me->gainEnergy(*rat);
	checkNear(me->energy, 10.0f, "the cap clamps a normal gain");
	const auto unarmed = std::make_shared<
		buffs::MonkEnergy::MonkAbility::UnarmedAbilityTracker>();
	unarmed->attachTo(*Dungeon::hero);
	me->gainEnergy(*rat);
	checkNear(me->energy, 11.0f,
	          "an ability in progress defers the energy cap");
	unarmed->detach();

	me->energy = 3.5f;
	me->cooldown = 2;
	checkStr(me->iconTextDisplay(), "2", "the icon text is the cooldown");
	checkNear(me->iconFadePercent(), 0.4f, "the fade is cooldown/5");
	check(!me->desc().isEmpty(), "MonkEnergy desc has text");
	spd::Bundle saved;
	me->storeInBundle(saved);
	checkNear(saved.getFloat("energy"), 3.5f, "energy is saved");
	checkInt(saved.getInt("cooldown"), 2, "cooldown is saved");
	const auto me2 = std::make_shared<buffs::MonkEnergy>();
	me2->restoreFromBundle(saved);
	checkNear(me2->energy, 3.5f, "energy round-trips");
	checkInt(me2->cooldown, 2, "cooldown round-trips");

	const auto focus =
		std::make_shared<buffs::MonkEnergy::MonkAbility::Focus::FocusBuff>();
	check(focus->type == buffs::Buff::buffType::POSITIVE,
	      "FocusBuff is POSITIVE");
	check(focus->announced, "FocusBuff is announced");
	checkInt(focus->icon(), ui::BuffIndicator::MIND_VISION,
	         "FocusBuff uses the MIND_VISION icon");

	const auto meditate = std::make_shared<
		buffs::MonkEnergy::MonkAbility::Meditate::MeditateResistance>();
	checkInt(meditate->actPriority(), actors::Actor::HERO_PRIO + 1,
	         "MeditateResistance acts just before the hero");
}

// -- Preparation ------------------------------------------------------------

void testPreparation() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));

	const auto p = std::make_shared<buffs::Preparation>();
	check(p->attachTo(*Dungeon::hero), "Preparation attaches");
	check(p->type == buffs::Buff::buffType::POSITIVE,
	      "Preparation is POSITIVE");
	checkInt(p->actPriority(), actors::Actor::BUFF_PRIO - 1,
	         "Preparation acts after other buffs");
	checkInt(p->indicatorColor(), 0x444444, "the action tint");
	check(!p->actionName().isEmpty(), "actionName has text");

	checkInt(buffs::Preparation::turnsReq(
	             buffs::Preparation::AttackLevel::LVL_1),
	         1, "LVL_1 needs 1 turn");
	checkInt(buffs::Preparation::turnsReq(
	             buffs::Preparation::AttackLevel::LVL_4),
	         9, "LVL_4 needs 9 turns");
	checkInt(buffs::Preparation::damageRolls(
	             buffs::Preparation::AttackLevel::LVL_3),
	         2, "LVL_3 rolls twice");
	checkNear(buffs::Preparation::baseDmgBonus(
	              buffs::Preparation::AttackLevel::LVL_2),
	          0.20f, "LVL_2 adds 20% damage");
	checkInt(buffs::Preparation::blinkDistance(
	             buffs::Preparation::AttackLevel::LVL_1),
	         1, "LVL_1 blinks 1 with no Assassin's Reach");

	spd::Bundle saved;
	saved.putInt("turnsInvis", 9);
	p->restoreFromBundle(saved);
	checkInt(p->attackLevel(), 4, "9 invisible turns are LVL_4");
	spd::Bundle out;
	p->storeInBundle(out);
	checkInt(out.getInt("turnsInvis"), 9, "turnsInvis round-trips");

	const auto defender = makeChar(6, 6, 1, 100);
	check(p->canKO(*defender), "LVL_4 can KO a 1% defender");
	defender->HP = 90;
	check(!p->canKO(*defender), "but not a 90% one");
}

// -- PrismaticGuard ---------------------------------------------------------

void testPrismaticGuard() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));
	Dungeon::hero->lvl = 1;

	const auto g = std::make_shared<buffs::PrismaticGuard>();
	check(g->attachTo(*Dungeon::hero), "PrismaticGuard attaches");
	check(g->type == buffs::Buff::buffType::POSITIVE,
	      "PrismaticGuard is POSITIVE");
	checkInt(g->icon(), ui::BuffIndicator::ARMOR,
	         "PrismaticGuard uses the ARMOR icon");
	checkInt(buffs::PrismaticGuard::maxHP(*Dungeon::hero), 12,
	         "level 1 max HP is 10+floor(2.5)");
	Dungeon::hero->lvl = 10;
	checkInt(buffs::PrismaticGuard::maxHP(*Dungeon::hero), 35,
	         "level 10 max HP is 10+25");
	checkInt(g->maxHP(), 35, "the instance forwards to Dungeon.hero");

	Dungeon::hero->lvl = 1;
	g->set(6);
	check(!g->isEmpowered(), "set() clears the Power of Many turns");
	checkNear(g->iconFadePercent(), 0.5f, "6 of 12 HP is half faded");
	checkStr(g->iconTextDisplay(), "6", "the icon text is the HP");
	check(!g->desc().isEmpty(), "desc has text");

	spd::Bundle saved;
	g->storeInBundle(saved);
	checkNear(saved.getFloat("hp"), 6.0f, "hp is saved");
	spd::Bundle empowered;
	empowered.putFloat("hp", 6.0f);
	empowered.putFloat("power_turns", 5.0f);
	g->restoreFromBundle(empowered);
	check(g->isEmpowered(), "power_turns > 0 is empowered");
}

// -- RevealedArea -----------------------------------------------------------

void testRevealedArea() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));

	const auto r = std::make_shared<buffs::RevealedArea>();
	check(r->attachTo(*Dungeon::hero), "RevealedArea attaches");
	check(r->type == buffs::Buff::buffType::POSITIVE,
	      "RevealedArea is POSITIVE");
	checkInt(r->icon(), ui::BuffIndicator::MIND_VISION,
	         "RevealedArea uses the MIND_VISION icon");
	r->pos = 34;
	r->depth = 7;
	r->branch = 1;
	check(!r->desc().isEmpty(), "desc has text");

	spd::Bundle saved;
	r->storeInBundle(saved);
	checkInt(saved.getInt("pos"), 34, "pos is saved");
	checkInt(saved.getInt("depth"), 7, "depth is saved");
	checkInt(saved.getInt("branch"), 1, "branch is saved");

	spd::Bundle restored;
	restored.putInt("branch", 2);
	restored.putInt("depth", 8);
	restored.putInt("pos", 12);
	const auto r2 = std::make_shared<buffs::RevealedArea>();
	r2->restoreFromBundle(restored);
	checkInt(r2->pos, 12, "pos round-trips");
	checkInt(r2->depth, 8, "depth round-trips");
	checkInt(r2->branch, 2, "branch round-trips");

	checkNear(r->iconFadePercent(), 0.0f,
	          "with no Seer Shot the fade clamps to 0");
	r->detach();
	check(Dungeon::hero->buff(kRevealed) == nullptr,
	      "detach removes the buff");
}

// -- SnipersMark ------------------------------------------------------------

void testSnipersMark() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	HeroScope heroScope(makeHero(5, 5));

	const auto s = std::make_shared<buffs::SnipersMark>();
	check(s->attachTo(*Dungeon::hero), "SnipersMark attaches");
	check(s->type == buffs::Buff::buffType::POSITIVE,
	      "SnipersMark is POSITIVE");
	checkNear(buffs::SnipersMark::DURATION, 4.0f,
	          "SnipersMark lasts 4 turns");
	checkInt(s->icon(), ui::BuffIndicator::MARK,
	         "SnipersMark uses the MARK icon");
	checkInt(s->indicatorColor(), 0x444444, "the action tint");
	checkInt(s->buffObject(), 0, "the object starts at 0");

	s->set(42, 0.5f);
	checkInt(s->buffObject(), 42, "set stores the object id");
	spd::Bundle saved;
	s->storeInBundle(saved);
	checkInt(saved.getInt("object"), 42, "object is saved");
	checkNear(saved.getFloat("bonus"), 0.5f, "bonus is saved");
}

// -- SuperNovaTracker -------------------------------------------------------

void testSuperNovaTracker() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	Dungeon::depth = 5;
	Dungeon::branch = 2;
	HeroScope heroScope(makeHero(5, 5));

	const auto n = std::make_shared<buffs::SuperNovaTracker>();
	check(n->attachTo(*Dungeon::hero), "SuperNovaTracker attaches");
	n->pos = 44;
	check(n->harmsAllies, "harmsAllies defaults to true");

	spd::Bundle saved;
	n->storeInBundle(saved);
	checkInt(saved.getInt("pos"), 44, "pos is saved");
	checkInt(saved.getInt("depth"), 5, "depth is captured at construction");
	checkInt(saved.getInt("branch"), 2, "branch is captured at construction");
	Dungeon::depth = 6;
	check(n->act(), "a tracker on another floor just spends a tick");
	Dungeon::depth = 5;

	spd::Bundle restored;
	restored.putInt("pos", 12);
	restored.putInt("depth", 5);
	restored.putInt("branch", 2);
	restored.putInt("left", 3);
	restored.putBool("harms_allies", false);
	const auto n2 = std::make_shared<buffs::SuperNovaTracker>();
	n2->restoreFromBundle(restored);
	checkInt(n2->pos, 12, "pos round-trips");
	check(!n2->harmsAllies, "harms_allies round-trips");
	spd::Bundle out;
	n2->storeInBundle(out);
	checkInt(out.getInt("left"), 3, "turnsLeft round-trips");

	const auto immune =
		std::make_shared<buffs::SuperNovaTracker::NovaBombImmune>();
	check(immune->immunities().contains(spd::String(kConjuredBomb)),
	      "NovaBombImmune is immune to ConjuredBomb");
}

}  // namespace

int main() {
	testRegistry();
	testInstanceOfChains();
	testAscensionChallenge();
	testBerserk();
	testChampionEnemy();
	testCombo();
	testGravityChaosTracker();
	testHeroDisguise();
	testMomentum();
	testMonkEnergy();
	testPreparation();
	testPrismaticGuard();
	testRevealedArea();
	testSnipersMark();
	testSuperNovaTracker();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks failed\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
