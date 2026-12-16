// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Dungeon
// (SPN v4.0.3). See Dungeon.h for what is ported and what is a documented
// stub.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Wandmaker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/MiningLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

using spd::game::com::watabou::utils::BArray;

// ---------------------------------------------------------------------------
// Statics (:182-214). Java's field initial values are all zero/false/empty;
// customSeedText's initialiser is "".
// ---------------------------------------------------------------------------

int32_t Dungeon::challenges = 0;
float Dungeon::mobsToChampion = 0.0f;

spd::Ref<actors::hero::Hero> Dungeon::hero;
spd::Ref<levels::Level> Dungeon::level;

QuickSlot Dungeon::quickslot;

int32_t Dungeon::depth = 0;
int32_t Dungeon::branch = 0;

spd::ArrayList<int32_t> Dungeon::generatedLevels;

int32_t Dungeon::gold = 0;
int32_t Dungeon::energy = 0;

spd::HashSet<int32_t> Dungeon::chapters;

spd::game::com::watabou::utils::SparseArray<
	spd::ArrayList<spd::Ref<items::Item>>>
	Dungeon::droppedItems;

int32_t Dungeon::initialVersion = 0;
int32_t Dungeon::version = 0;

bool Dungeon::daily = false;
bool Dungeon::dailyReplay = false;
spd::String Dungeon::customSeedText;
int64_t Dungeon::seed = 0;
int64_t Dungeon::lastPlayed = 0;

namespace {
// SEAM: Dungeon.hero as a Char -- see Dungeon.h. Default: no hero.
Dungeon::HeroCharProvider g_heroCharProvider = nullptr;

// The RegularLevel newGame() built. Function-local so static initialisation
// order cannot bite (the same reason LimitedDrops::values() is).
spd::Ref<levels::RegularLevel>& starterLevelSlot() {
	static spd::Ref<levels::RegularLevel> slot;
	return slot;
}

// Dungeon.hero as a Char, installed by newGame(). Reads the static each call,
// so it follows hero replacement and returns null after resetRun().
actors::Char* currentHeroAsChar() {
	return Dungeon::hero.get();
}

// Java: private static boolean[] passable; (:1025) -- one shared scratch
// array, returned by findPassable and mutated by callers (Dungeon.flee).
spd::game::com::watabou::utils::BoolArray g_passable;

// Java's `new SimpleDateFormat("yyyy-MM-dd", Locale.ROOT)` over
// `new Date(SPDSettings.lastDaily())` in UTC (initSeed :221-223). The date
// formatter is not ported, so the civil date is computed directly
// (Howard Hinnant's days-from-civil inverse, exact for the whole range).
std::string utcDateYmd(int64_t millis) {
	int64_t days = millis / 86400000;
	if (millis < 0 && millis % 86400000 != 0) days--;

	const int64_t z = days + 719468;
	const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	const unsigned doe = static_cast<unsigned>(z - era * 146097);
	const unsigned yoe =
		(doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int64_t y = static_cast<int64_t>(yoe) + era * 400;
	const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	const unsigned mp = (5 * doy + 2) / 153;
	const unsigned d = doy - (153 * mp + 2) / 5 + 1;
	const unsigned m = mp < 10 ? mp + 3 : mp - 9;
	if (m <= 2) y++;

	char buf[32];
	std::snprintf(buf, sizeof buf, "%04lld-%02u-%02u",
	              static_cast<long long>(y), m, d);
	return std::string(buf);
}

// Buff names findPassable()/flee() query. The buffs themselves are unported;
// the exact dotted names are the -fno-rtti class identity (Buff.h's rule).
const char* const AMOK =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const TERROR =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const DREAD =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";

}  // namespace

namespace {

// ---------------------------------------------------------------------------
// The Java class names of the 15 concrete Level subclasses. They MUST match
// the names in src/compat/bundle_class_registry.generated.cpp -- that registry
// is what turns each into a loud unportedClass() abort.
// ---------------------------------------------------------------------------

const char* const SEWER_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel";
const char* const SEWER_BOSS_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.SewerBossLevel";
const char* const PRISON_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel";
const char* const PRISON_BOSS_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel";
const char* const CAVES_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel";
const char* const CAVES_BOSS_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel";
const char* const CITY_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel";
const char* const CITY_BOSS_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel";
const char* const HALLS_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel";
const char* const HALLS_BOSS_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel";
const char* const LAST_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel";
const char* const MINING_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";
const char* const VAULT_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel";
const char* const DEAD_END_LEVEL =
	"com.shatteredpixel.shatteredpixeldungeon.levels.DeadEndLevel";

// Java: Dungeon.hero.belongings.getItem(Amulet.class) != null. The port's
// Belongings::getItem takes the dotted class name (Amulet is ported).
const char* const AMULET =
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet";

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t wrapMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

// Java: depth + 1000*branch, used by levelHasBeenGenerated and newLevel.
int32_t levelId(int depth, int branch) {
	return wrapAdd(depth, wrapMul(1000, branch));
}

// Loud refusal, the same policy as the registry's unportedClass().
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported",
		method, dependency);
}

// Challenges::isChallenged(int) reads Dungeon.challenges through its provider
// seam (Challenges.h). Dungeon is now ported, so it installs the real
// provider; a test may still override it.
int32_t dungeonChallengesProvider() {
	return Dungeon::challenges;
}

const bool kChallengesProviderInstalled = []() {
	Challenges::setChallengesProvider(&dungeonChallengesProvider);
	return true;
}();

}  // namespace

// ---------------------------------------------------------------------------
// LimitedDrops (:104-180)
// ---------------------------------------------------------------------------

Dungeon::LimitedDrops Dungeon::LimitedDrops::STRENGTH_POTIONS = {"STRENGTH_POTIONS", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::UPGRADE_SCROLLS = {"UPGRADE_SCROLLS", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::ARCANE_STYLI = {"ARCANE_STYLI", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::ENCH_STONE = {"ENCH_STONE", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::INT_STONE = {"INT_STONE", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::TRINKET_CATA = {"TRINKET_CATA", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::LAB_ROOM = {"LAB_ROOM", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::SWARM_HP = {"SWARM_HP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::NECRO_HP = {"NECRO_HP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::BAT_HP = {"BAT_HP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::WARLOCK_HP = {"WARLOCK_HP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::COOKING_HP = {"COOKING_HP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::BLANDFRUIT_SEED = {"BLANDFRUIT_SEED", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::SLIME_WEP = {"SLIME_WEP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::SKELE_WEP = {"SKELE_WEP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::THEIF_MISC = {"THEIF_MISC", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::GUARD_ARM = {"GUARD_ARM", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::SHAMAN_WAND = {"SHAMAN_WAND", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::DM200_EQUIP = {"DM200_EQUIP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::GOLEM_EQUIP = {"GOLEM_EQUIP", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::VELVET_POUCH = {"VELVET_POUCH", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::SCROLL_HOLDER = {"SCROLL_HOLDER", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::POTION_BANDOLIER = {"POTION_BANDOLIER", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::MAGICAL_HOLSTER = {"MAGICAL_HOLSTER", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::LORE_SEWERS = {"LORE_SEWERS", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::LORE_PRISON = {"LORE_PRISON", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::LORE_CAVES = {"LORE_CAVES", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::LORE_CITY = {"LORE_CITY", 0};
Dungeon::LimitedDrops Dungeon::LimitedDrops::LORE_HALLS = {"LORE_HALLS", 0};

// Java: values() -- declaration order. Function-local so static initialisation
// order cannot bite (the constants themselves are constant-initialised).
const std::array<Dungeon::LimitedDrops*, 29>& Dungeon::LimitedDrops::values() {
	static const std::array<LimitedDrops*, 29> v = {{
		&STRENGTH_POTIONS, &UPGRADE_SCROLLS, &ARCANE_STYLI, &ENCH_STONE,
		&INT_STONE, &TRINKET_CATA, &LAB_ROOM, &SWARM_HP, &NECRO_HP, &BAT_HP,
		&WARLOCK_HP, &COOKING_HP, &BLANDFRUIT_SEED, &SLIME_WEP, &SKELE_WEP,
		&THEIF_MISC, &GUARD_ARM, &SHAMAN_WAND, &DM200_EQUIP, &GOLEM_EQUIP,
		&VELVET_POUCH, &SCROLL_HOLDER, &POTION_BANDOLIER, &MAGICAL_HOLSTER,
		&LORE_SEWERS, &LORE_PRISON, &LORE_CAVES, &LORE_CITY, &LORE_HALLS,
	}};
	return v;
}

// Java: public boolean dropped() (:150-152)
bool Dungeon::LimitedDrops::dropped() const {
	return count != 0;
}

// Java: public void drop() (:153-155)
void Dungeon::LimitedDrops::drop() {
	count = 1;
}

// Java: public static void reset() (:157-161)
void Dungeon::LimitedDrops::reset() {
	for (LimitedDrops* lim : values()) {
		lim->count = 0;
	}
}

// Java: public static void store(Bundle) (:163-167)
void Dungeon::LimitedDrops::store(spd::Bundle& bundle) {
	for (LimitedDrops* lim : values()) {
		bundle.putInt(lim->name, lim->count);
	}
}

// Java: public static void restore(Bundle) (:169-178) -- a missing key resets
// to 0.
void Dungeon::LimitedDrops::restore(spd::Bundle& bundle) {
	for (LimitedDrops* lim : values()) {
		if (bundle.contains(lim->name)) {
			lim->count = bundle.getInt(lim->name);
		} else {
			lim->count = 0;
		}
	}
}

// ---------------------------------------------------------------------------
// Setup stubs (:217-287)
// ---------------------------------------------------------------------------

void Dungeon::initSeed() {
	if (daily) {
		// Ensures that daily seeds are not in the range of user-enterable
		// seeds.
		seed = SPDSettings::lastDaily() + utils::DungeonSeed::TOTAL_SEEDS;
		customSeedText = utcDateYmd(SPDSettings::lastDaily());
	} else if (!SPDSettings::customSeed().empty()) {
		customSeedText = SPDSettings::customSeed();
		seed = utils::DungeonSeed::convertFromText(customSeedText);
	} else {
		customSeedText = "";
		seed = utils::DungeonSeed::randomSeed();
	}
}

void Dungeon::init() {
	initialVersion = version = levels::Level::GAME_VERSION_CODE;
	challenges = SPDSettings::challenges();
	mobsToChampion = 1.0f;

	actors::Actor::clear();
	actors::Actor::resetNextID();

	// offset seed slightly to avoid output patterns
	spd::game::com::watabou::utils::Random::pushGenerator(
		static_cast<int64_t>(static_cast<uint64_t>(seed) + 1u));

	// Java: Scroll.initLabels(); Potion.initColors(); Ring.initGems().
	// These three identification tables are still unported (Scroll.h /
	// Potion.h / Ring.h document the handler seam), so the calls are absent;
	// nothing else in init() depends on them.

	levels::rooms::special::SpecialRoom::initForRun();
	levels::rooms::secret::SecretRoom::initForRun();

	items::Generator::fullReset();

	spd::game::com::watabou::utils::Random::popGenerator();

	Statistics::reset();
	journal::Notes::reset();

	quickslot.reset();
	// Java: QuickSlotButton.reset(); Toolbar.swappedQuickslots = false;
	// Both are UI (unported).

	depth = 1;
	branch = 0;
	generatedLevels.clear();

	gold = 0;
	energy = 0;

	droppedItems.clear();

	LimitedDrops::reset();

	chapters.clear();

	actors::mobs::npcs::Ghost::Quest::reset();
	actors::mobs::npcs::Wandmaker::Quest::reset();
	actors::mobs::npcs::Blacksmith::Quest::reset();
	actors::mobs::npcs::Imp::Quest::reset();

	hero = spd::makeRef<actors::hero::Hero>();
	hero->live();  // Hero::live() is still a loud stub in Hero.cpp.

	Badges::reset();

	if (!GamesInProgress::selectedClass.has_value()) {
		// Java dereferences the (non-null) selected class.
		spd::throwJavaException(
			"NullPointerException",
			"Dungeon::init(): GamesInProgress.selectedClass is null");
	}
	actors::hero::initHero(*hero);
}

// ---------------------------------------------------------------------------
// New game
// ---------------------------------------------------------------------------
namespace {

namespace painters = levels::painters;
namespace rooms = levels::rooms;
namespace standard_rooms = levels::rooms::standard;
namespace entrance_rooms = levels::rooms::standard::entrance;
namespace exit_rooms = levels::rooms::standard::exit;
namespace special_rooms = levels::rooms::special;
namespace secret_rooms = levels::rooms::secret;

// The starter floor's registry name. It is not a Java class: the real
// SewerLevel is still an unported registry stub, so no real level name may be
// claimed here. Saving a run is unported, so nothing ever restores this name.
constexpr const char* STARTER_LEVEL_NAME =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HeadlessStarterLevel";

// RegularPainter without the optional decoration passes: their content
// (patches, plants, traps, mobs) is unported. Water/grass keep Java's default
// 0 fill and nTraps stays 0, so no unported pass is ever reached.
class StarterPainter : public painters::RegularPainter {
protected:
	void decorate(levels::Level& level,
	              spd::ArrayList<rooms::Room*>& roomList) override {
		(void)level;
		(void)roomList;
	}
};

// A real RegularLevel for depth 1: the entrance and exit rooms are the ported
// EntranceRoom/ExitRoom (their variant selectors fall back to the base class
// while the concrete variants are unported), the rest are EmptyRoom, and no
// special/secret room is created because none of the concrete ones is ported.
class StarterLevel : public levels::RegularLevel {
public:
	const char* javaClassName() const override { return STARTER_LEVEL_NAME; }

	// The starter floor is deliberately empty: Level::createMob() and the item
	// tables are unported, so the base createMobs()/createItems() would abort.
	void createMobs() override {}
	void createItems() override {}

protected:
	RoomList initRooms() override {
		RoomList list;
		roomEntrance = spd::Ref<rooms::Room>(
			entrance_rooms::EntranceRoom::createEntrance());
		list.add(roomEntrance);
		roomExit =
			spd::Ref<rooms::Room>(exit_rooms::ExitRoom::createExit());
		list.add(roomExit);
		// Four plain rooms give the loop/figure-eight builder enough shape to
		// place a connected floor (the stage test builds the same way).
		for (int i = 0; i < 4; ++i) {
			list.add(spd::makeRef<standard_rooms::EmptyRoom>());
		}
		return list;
	}

	spd::Ref<painters::Painter> painter() override {
		return spd::makeRef<StarterPainter>();
	}
};

}  // namespace

// Java: the new game is HeroSelectScene -> InterlevelScene(DESCEND) ->
// Dungeon.init() (:233-287) then newLevel() (:297-404) and
// switchLevel(level, -1) (:464-518). The interactive screens, GamesInProgress
// and the concrete SewerLevel are unported, so this composes the representable
// part; every skipped system is named below.
spd::Ref<levels::RegularLevel> Dungeon::newGame() {
	return newGame(actors::hero::HeroClass::WARRIOR);
}

spd::Ref<levels::RegularLevel> Dungeon::newGame(
	actors::hero::HeroClass heroClass) {
	// Java's InterlevelScene/HeroSelectScene call initSeed() (:217-231)
	// before init(). A daily run derives its seed from the saved date; a
	// custom seed text is converted to its seed. Otherwise the caller's
	// Dungeon::seed is used as-is (the headless entry point: the interactive
	// seed picker is UI and unported).
	if (daily) {
		initSeed();
	} else if (!customSeedText.isEmpty() ||
	           !SPDSettings::customSeed().empty()) {
		if (customSeedText.isEmpty()) {
			customSeedText = SPDSettings::customSeed();
		}
		seed = utils::DungeonSeed::convertFromText(customSeedText);
	}

	resetRun();

	// Java (:235): initialVersion = version = Game.versionCode.
	initialVersion = version = levels::Level::GAME_VERSION_CODE;
	// Java (:237): mobsToChampion = 1;
	mobsToChampion = 1.0f;
	// Java (:236): challenges = SPDSettings.challenges(). The full SPDSettings
	// is unported: Dungeon::challenges keeps the caller's value (0 = no
	// challenges) and isChallenged() already reads it.

	// Java (:240). clear() already ran in resetRun().
	actors::Actor::resetNextID();

	// Java (:243-254): Random.pushGenerator(seed+1) ... resetGenerators().
	// A balanced push/pop preserves any caller generator already on the stack
	// (seedForDepth uses the same discipline); seed+1 wraps like Java.
	spd::game::com::watabou::utils::Random::pushGenerator(
		static_cast<int64_t>(static_cast<uint64_t>(seed) + 1u));
	// Java (:245-247): Scroll.initLabels(); Potion.initColors();
	// Ring.initGems(); -- the three identification tables are unported (those
	// classes keep Java's handler==null fallback).
	// Java (:249-250): the room pools, both ported.
	special_rooms::SpecialRoom::initForRun();
	secret_rooms::SecretRoom::initForRun();
	// Java (:252): Generator.fullReset(); ported.
	items::Generator::fullReset();
	spd::game::com::watabou::utils::Random::popGenerator();

	// Java (:256). Statistics is ported; its GamesInProgress seam keeps the
	// Java field default (false) while GamesInProgress is unported.
	Statistics::reset();

	// Java (:257): Notes.reset(); -- Notes is unported.
	// Java (:259-261): quickslot.reset(); QuickSlotButton.reset();
	// Toolbar.swappedQuickslots = false;
	quickslot.reset();  // QuickSlotButton/Toolbar are unported UI.

	// Java (:263-265). generatedLevels was cleared by resetRun().
	depth = 1;
	branch = 0;

	// Java (:281-286): hero = new Hero(); hero.live(); Badges.reset();
	// GamesInProgress.selectedClass.initHero(hero);
	// Hero::live() (Regeneration/Hunger) and Badges are unported; the Hero
	// constructor already sets HP/HT/STR and there are no buffs yet.
	// GamesInProgress is unported, so the caller supplies the class.
	auto createdHero = spd::makeRef<actors::hero::Hero>();
	createdHero->heroClass = heroClass;
	hero = createdHero;
	setHeroCharProvider(&currentHeroAsChar);
	actors::hero::initHero(*createdHero);

	// Level generation. newLevel() still refuses every concrete Level class
	// (registry stubs), so build the starter floor directly, under the same
	// per-depth generator Level::create() would push (:316/:435).
	spd::Ref<levels::RegularLevel> starter = spd::makeRef<StarterLevel>();
	spd::game::com::watabou::utils::Random::pushGenerator(seedCurDepth());
	while (!starter->build()) {
		// Level::create() retries build() after resetting its containers. A
		// failed paint has already consumed its draws; a fresh instance plus
		// the continuing generator is the same retry without protected access.
		starter = spd::makeRef<StarterLevel>();
	}
	starter->buildFlagMaps();
	starter->cleanWalls();
	spd::game::com::watabou::utils::Random::popGenerator();

	// newLevel()'s generatedLevels/deepestFloor bookkeeping is not repeated:
	// the starter level has no save-registry class name to restore, so it must
	// not be recorded as a generated (save/loadable) floor.

	starterLevelSlot() = starter;
	level = starter;

	// Java newLevel() bookkeeping (:388-403). The starter floor is not a dead
	// end, so it counts as generated and updates the deepest-floor statistics
	// exactly like the real newLevel() above would.
	const int32_t id = levelId(depth, branch);
	if (!generatedLevels.contains(id)) {
		generatedLevels.add(id);
	}
	if (depth > Statistics::deepestFloor && branch == 0) {
		Statistics::deepestFloor = depth;
		Statistics::completedWithNoKilling = Statistics::qualifiedForNoKilling;
	}
	Statistics::qualifiedForBossRemainsBadge = false;
	Statistics::qualifiedForNoKilling = !bossLevel();
	Statistics::qualifiedForBossChallengeBadge = false;

	// Java switchLevel (:464-518) position resolution: -1 (or an invalid
	// cell) means the level's entrance transition. This shortcut does not run
	// switchLevel (the real flow's InterlevelScene does); GameScene::create()
	// seeds the scheduler with Actor::init() when the scene boots.
	int pos = starter->entrance();
	if (pos < 0 || pos >= starter->length() || starter->invalidHeroPos(pos)) {
		spd::Ref<levels::features::LevelTransition> t =
			starter->getTransition(std::nullopt);
		if (!t) {
			spd::throwJavaException(
				"NullPointerException",
				"Dungeon::newGame(): the starter level has no entrance "
				"transition");
		}
		pos = t->cell();
	}
	hero->pos = pos;
	hero->viewDistance = starter->viewDistance;
	hero->curAction = nullptr;
	hero->lastAction = nullptr;

	return starter;
}

// Port addition, not a Java method; see Dungeon.h.
void Dungeon::resetRun() {
	// Scheduler first: it holds Ref<Actor>s, and docs/HANDOVER.md risk 5 warns
	// about parked actors outliving their owner.
	actors::Actor::clear();
	hero = nullptr;
	level = nullptr;
	starterLevelSlot() = nullptr;
	setHeroCharProvider(nullptr);

	depth = 0;
	branch = 0;
	mobsToChampion = 0.0f;
	initialVersion = 0;
	version = 0;

	generatedLevels.clear();
	gold = 0;
	energy = 0;
	droppedItems.clear();
	chapters.clear();
	LimitedDrops::reset();
	quickslot.reset();

	// Deliberately kept: seed, challenges, daily/dailyReplay, customSeedText
	// and lastPlayed are run parameters/settings (initSeed() and SPDSettings
	// own them), not world state.
}

// Port addition, not a Java method; see Dungeon.h.
spd::Ref<levels::RegularLevel> Dungeon::starterLevel() {
	return starterLevelSlot();
}

// ---------------------------------------------------------------------------
// Challenges and generated levels (:289-295)
// ---------------------------------------------------------------------------

// Java: public static boolean isChallenged(int mask) (:289-291)
bool Dungeon::isChallenged(int32_t mask) {
	return (challenges & mask) != 0;
}

// Java: public static boolean levelHasBeenGenerated(int depth, int branch)
// (:293-295)
bool Dungeon::levelHasBeenGenerated(int depth, int branch) {
	return generatedLevels.contains(levelId(depth, branch));
}

// ---------------------------------------------------------------------------
// newLevel (:297-404)
// ---------------------------------------------------------------------------

// The switch from newLevel() (:303-375), extracted unchanged.
const char* Dungeon::levelClassName(int depth, int branch) {
	if (branch == 0) {
		switch (depth) {
		case 1:
		case 2:
		case 3:
		case 4:
			return SEWER_LEVEL;
		case 5:
			return SEWER_BOSS_LEVEL;
		case 6:
		case 7:
		case 8:
		case 9:
			return PRISON_LEVEL;
		case 10:
			return PRISON_BOSS_LEVEL;
		case 11:
		case 12:
		case 13:
		case 14:
			return CAVES_LEVEL;
		case 15:
			return CAVES_BOSS_LEVEL;
		case 16:
		case 17:
		case 18:
		case 19:
			return CITY_LEVEL;
		case 20:
			return CITY_BOSS_LEVEL;
		case 21:
		case 22:
		case 23:
		case 24:
			return HALLS_LEVEL;
		case 25:
			return HALLS_BOSS_LEVEL;
		case 26:
			return LAST_LEVEL;
		default:
			return DEAD_END_LEVEL;
		}
	} else if (branch == 1) {
		switch (depth) {
		case 11:
		case 12:
		case 13:
		case 14:
			return MINING_LEVEL;
		case 16:
		case 17:
		case 18:
		case 19:
			return VAULT_LEVEL;
		default:
			return DEAD_END_LEVEL;
		}
	}
	return DEAD_END_LEVEL;
}

// Static-archive linkage: newLevel() names MiningLevel/VaultLevel only by the
// dotted registry string (levelClassName), so a static library would drop
// their translation units and SPD_REGISTER_CLASS initialisers -- and entering
// the branch levels would hit the generated unportedClass() stub instead of
// the real C++ classes. These never-invoked thunks supply the missing
// references; the volatile reads in newLevel() stop the optimiser discarding
// them (Level.cpp kLinkPiranha pattern).
spd::Ref<levels::MiningLevel> (*volatile const kLinkMiningLevel)() = []() {
	return spd::makeRef<levels::MiningLevel>();
};
spd::Ref<levels::VaultLevel> (*volatile const kLinkVaultLevel)() = []() {
	return spd::makeRef<levels::VaultLevel>();
};

// Java: public static Level newLevel() (:297-404)
spd::Ref<levels::Level> Dungeon::newLevel() {
	Dungeon::level = nullptr;
	starterLevelSlot() = nullptr;
	actors::Actor::clear();

	const char* className = levelClassName(depth, branch);

	// Keep the hand-registered level TUs linked (see the thunks above).
	(void)kLinkMiningLevel;
	(void)kLinkVaultLevel;

	// Java: `level = new SewerLevel();` ... The registry stub for each of the
	// 15 concrete classes aborts with the class's Java name (they are not
	// half-ported). Once a class is ported and registered, this constructs it.
	spd::Bundlable* created = spd::newInstance(className);
	if (created == nullptr) {
		// Java: level.create() on a null level -> NPE. All table names ARE in
		// the registry, so this only fires if the registry and table drift.
		spd::throwJavaException(
			"NullPointerException",
			"Dungeon::newLevel(): no registered class named '%s'", className);
	}
	// Valid downcast: every class in the table extends Level.
	const spd::Ref<levels::Level> newLevel(
		static_cast<levels::Level*>(created));

	// dead end levels get cleared, don't count as generated
	if (std::strcmp(className, DEAD_END_LEVEL) != 0) {
		const int32_t id = levelId(depth, branch);
		if (!generatedLevels.contains(id)) {
			generatedLevels.add(id);
		}

		if (depth > Statistics::deepestFloor && branch == 0) {
			Statistics::deepestFloor = depth;

			if (Statistics::qualifiedForNoKilling) {
				Statistics::completedWithNoKilling = true;
			} else {
				Statistics::completedWithNoKilling = false;
			}
		}
	}

	Statistics::qualifiedForBossRemainsBadge = false;

	newLevel->create();

	if (branch == 0) Statistics::qualifiedForNoKilling = !bossLevel();
	Statistics::qualifiedForBossChallengeBadge = false;

	return newLevel;
}

// Java: public static void resetLevel() (:406-412)
void Dungeon::resetLevel() {
	actors::Actor::clear();

	if (!level) {
		spd::throwJavaException("NullPointerException",
		                        "Dungeon::resetLevel(): Dungeon.level is null");
	}
	level->reset();
	switchLevel(level, level->entrance());
}

// ---------------------------------------------------------------------------
// Seeds (:414-431)
// ---------------------------------------------------------------------------

// Java: public static long seedCurDepth() (:414-416)
int64_t Dungeon::seedCurDepth() {
	return seedForDepth(depth, branch);
}

// Java: public static long seedForDepth(int depth, int branch) (:418-431)
int64_t Dungeon::seedForDepth(int depth, int branch) {
	// Java int arithmetic wraps; the sums here are tiny in practice.
	int lookAhead = wrapAdd(depth, wrapMul(30, branch));

	spd::game::com::watabou::utils::Random::pushGenerator(seed);

	for (int i = 0; i < lookAhead; i++) {
		// we don't care about these values, just need to go through them
		spd::game::com::watabou::utils::Random::Long();
	}
	const int64_t result = spd::game::com::watabou::utils::Random::Long();

	spd::game::com::watabou::utils::Random::popGenerator();
	return result;
}

// ---------------------------------------------------------------------------
// Depth queries (:433-462)
// ---------------------------------------------------------------------------

// Java: public static boolean shopOnLevel() (:433-435)
bool Dungeon::shopOnLevel() {
	return depth == 6 || depth == 11 || depth == 16;
}

// Java: public static boolean bossLevel() (:437-439)
bool Dungeon::bossLevel() {
	return bossLevel(depth);
}

// Java: public static boolean bossLevel(int depth) (:441-443)
bool Dungeon::bossLevel(int depth) {
	return depth == 5 || depth == 10 || depth == 15 || depth == 20 ||
	       depth == 25;
}

// Java: public static int scalingDepth() (:447-453)
int32_t Dungeon::scalingDepth() {
	if (hero != nullptr &&
	    !hero->buffs("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	                 "AscensionChallenge").isEmpty()) {
		return 26;
	}
	return depth;
}

// Java: public static boolean interfloorTeleportAllowed() (:455-462)
bool Dungeon::interfloorTeleportAllowed() {
	if (!level) {
		spd::throwJavaException("NullPointerException",
		                        "Dungeon::interfloorTeleportAllowed(): "
		                        "Dungeon.level is null");
	}
	if (level->locked) {
		return false;
	}
	// Java: level instanceof MiningLevel || level instanceof VaultLevel.
	// Exact-name compare: the registry has no inheritance graph (no subclass
	// is ported today).
	const char* const name = level->javaClassName();
	if (std::strcmp(name, MINING_LEVEL) == 0 ||
	    std::strcmp(name, VAULT_LEVEL) == 0) {
		return false;
	}
	if (hero != nullptr &&
	    hero->belongings.getItem(AMULET) != nullptr) {
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------
// switchLevel (:464-518)
// ---------------------------------------------------------------------------

void Dungeon::switchLevel(spd::Ref<levels::Level> level, int32_t pos) {
	if (level == nullptr) {
		// Java dereferences the argument immediately (NPE).
		spd::throwJavaException("NullPointerException",
		                        "Dungeon::switchLevel(): level is null");
	}

	// Position of -2 specifically means trying to place the hero at the exit.
	if (pos == -2) {
		spd::Ref<levels::features::LevelTransition> t =
			level->getTransition(
				levels::features::LevelTransition::Type::REGULAR_EXIT);
		if (t != nullptr) pos = t->cell();
	}

	// Place the hero at the entrance if out of the map (often pos = -1) or on
	// invalid terrain (except in the mining level, where that happens).
	if (pos < 0 || pos >= level->length() || level->invalidHeroPos(pos)) {
		spd::Ref<levels::features::LevelTransition> t =
			level->getTransition(std::nullopt);
		if (!t) {
			// Java: level.getTransition(null).cell() -> NPE
			spd::throwJavaException(
				"NullPointerException",
				"Dungeon::switchLevel(): level has no entrance transition");
		}
		pos = t->cell();
	}

	spd::game::com::watabou::utils::PathFinder::setMapSize(level->width(),
	                                                       level->height());

	Dungeon::level = level;

	if (hero == nullptr) {
		// Java: hero.pos = pos; -> NPE. The port refuses loudly instead of
		// dereferencing a null Ref (pinned by
		// tests/dungeon/test_dungeon_fatal.cpp).
		spd::throwJavaException("NullPointerException",
		                        "Dungeon::switchLevel(): Dungeon.hero is null");
	}

	hero->pos = pos;

	// Java: if (hero.buff(AscensionChallenge.class) != null)
	//           hero.buff(...).onLevelSwitch();
	const spd::Ref<actors::buffs::AscensionChallenge> ascension =
		std::static_pointer_cast<actors::buffs::AscensionChallenge>(
			hero->buff(
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"AscensionChallenge"));
	if (ascension != nullptr) {
		ascension->onLevelSwitch();
	}

	actors::mobs::Mob::restoreAllies(*level, pos);

	actors::Actor::init();

	level->addRespawner();

	// Displace a mob standing on the hero's cell (:486-496). Java indexes
	// passable[] unchecked; the port skips neighbours outside the map.
	for (const spd::Ref<actors::mobs::Mob>& m : level->mobs) {
		if (m->pos == hero->pos &&
		    !actors::Char::hasProp(m.get(),
		                           actors::Char::Property::IMMOVABLE)) {
			for (const int32_t i :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
				const int next = m->pos + i;
				if (next < 0 || next >= level->length()) continue;
				if (actors::Actor::findChar(next) == nullptr &&
				    level->passable[static_cast<size_t>(next)]) {
					m->pos = next;
					break;
				}
			}
		}
	}

	// Java: Light light = hero.buff( Light.class );
	//       hero.viewDistance = light == null ? level.viewDistance
	//           : Math.max( Light.DISTANCE, level.viewDistance );
	const spd::Ref<actors::buffs::Light> light =
		std::static_pointer_cast<actors::buffs::Light>(hero->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light"));
	hero->viewDistance =
		light == nullptr
		    ? level->viewDistance
		    : std::max(static_cast<int>(actors::buffs::Light::DISTANCE),
		               static_cast<int>(level->viewDistance));

	hero->curAction = nullptr;
	hero->lastAction = nullptr;

	observe();

	// Java wraps saveAll() in a try/catch, but the port's save stack is
	// unported (Dungeon::saveAll is a loud stub), so it is not called.
	// SEAM(Wave 38 D): call Dungeon::saveAll() once the save stack lands.
}

// ---------------------------------------------------------------------------
// dropToChasm (:520-527)
// ---------------------------------------------------------------------------

void Dungeon::dropToChasm(spd::Ref<items::Item> item) {
	const int32_t d = wrapAdd(depth, 1);
	// Java: ArrayList<Item> dropped = Dungeon.droppedItems.get(depth);
	// IntMap.get returns null for a missing key; the value type here is not
	// nullable, so the port uses find() (the documented SparseArray idiom).
	spd::ArrayList<spd::Ref<items::Item>>* dropped = droppedItems.find(d);
	if (dropped == nullptr) {
		droppedItems.put(d, spd::ArrayList<spd::Ref<items::Item>>());
		dropped = droppedItems.find(d);
	}
	dropped->add(item);
}

// ---------------------------------------------------------------------------
// Hero seam (Dungeon.java:185)
// ---------------------------------------------------------------------------

void Dungeon::setHeroCharProvider(HeroCharProvider provider) {
	g_heroCharProvider = provider;
}

// Hero is not representable as a Char in this build (see Dungeon.h). A null
// provider means "no hero"; a set `hero` with no provider is a wiring bug and
// is refused rather than silently treated as no hero.
actors::Char* Dungeon::heroChar() {
	if (g_heroCharProvider != nullptr) {
		return g_heroCharProvider();
	}
	if (Dungeon::hero != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Dungeon::heroChar(): Dungeon.hero is set but no heroChar provider "
			"is installed. Hero is not ported; install a provider with "
			"Dungeon::setHeroCharProvider().");
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// Pathing (:1025-1094)
// ---------------------------------------------------------------------------

namespace {

// Java: private static void setupPassable() (:1027-1032)
void setupPassable(int length) {
	if (g_passable.size() != static_cast<size_t>(length)) {
		g_passable.assign(static_cast<size_t>(length), 0);
	} else {
		BArray::setFalse(g_passable);
	}
}

// Java's unchecked array reads throw ArrayIndexOutOfBoundsException; the port
// refuses loudly instead of reading out of bounds.
void checkPathArray(const spd::game::com::watabou::utils::BoolArray& a,
                    int length, const char* what) {
	if (a.size() < static_cast<size_t>(length)) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Dungeon: %s is shorter than Dungeon.level.length()", what);
	}
}

}  // namespace

// Java: public static boolean[] findPassable(Char ch, boolean[] pass,
//         boolean[] vis, boolean chars) (:1034-1036)
spd::game::com::watabou::utils::BoolArray& Dungeon::findPassable(
	actors::Char& ch, spd::game::com::watabou::utils::BoolArray& pass,
	spd::game::com::watabou::utils::BoolArray& vis, bool chars) {
	return findPassable(ch, pass, vis, chars, chars);
}

// Java: findPassable(..., boolean considerLarge) (:1038-1061)
spd::game::com::watabou::utils::BoolArray& Dungeon::findPassable(
	actors::Char& ch, spd::game::com::watabou::utils::BoolArray& pass,
	spd::game::com::watabou::utils::BoolArray& vis, bool chars,
	bool considerLarge) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Dungeon::findPassable(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;
	const int length = level.length();
	setupPassable(length);
	checkPathArray(pass, length, "findPassable's pass");
	checkPathArray(vis, length, "findPassable's vis");

	if (ch.flying || ch.buff(AMOK) != nullptr) {
		BArray::or_(pass, level.avoid, g_passable);
	} else {
		std::copy(pass.begin(), pass.begin() + length, g_passable.begin());
	}

	if (considerLarge && actors::Char::hasProp(&ch, actors::Char::Property::LARGE)) {
		BArray::and_(g_passable, level.openSpace, g_passable);
	}

	ch.modifyPassable(g_passable);

	if (chars) {
		for (const spd::Ref<actors::Actor>& c : actors::Actor::chars()) {
			actors::Char* const cc = c->asChar();
			SPD_ASSERT(cc != nullptr, "Dungeon::findPassable: chars() held a non-Char");
			const int at = cc->charPos();
			if (at >= 0 && at < length && vis[static_cast<size_t>(at)]) {
				g_passable[static_cast<size_t>(at)] = 0;
			}
		}
	}

	return g_passable;
}

// Java: public static PathFinder.Path findPath(Char ch, int to,
//         boolean[] pass, boolean[] vis, boolean chars) (:1063-1067)
std::optional<spd::game::com::watabou::utils::PathFinder::Path>
Dungeon::findPath(actors::Char& ch, int to,
                  spd::game::com::watabou::utils::BoolArray& pass,
                  spd::game::com::watabou::utils::BoolArray& vis, bool chars) {
	spd::game::com::watabou::utils::PathFinder::Path out;
	if (!spd::game::com::watabou::utils::PathFinder::find(
			ch.pos, to, findPassable(ch, pass, vis, chars), out)) {
		return std::nullopt;
	}
	return out;
}

// Java: public static int findStep(Char ch, int to, boolean[] pass,
//         boolean[] visible, boolean chars) (:1069-1077)
int Dungeon::findStep(actors::Char& ch, int to,
                      spd::game::com::watabou::utils::BoolArray& pass,
                      spd::game::com::watabou::utils::BoolArray& visible,
                      bool chars) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Dungeon::findStep(): Dungeon.level is null");
	}
	if (Dungeon::level->adjacent(ch.pos, to)) {
		if (actors::Actor::findChar(to) == nullptr) {
			if (to < 0 || to >= Dungeon::level->length() ||
			    static_cast<size_t>(to) >= pass.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Dungeon::findStep(): pass[%d] is outside the level", to);
			}
			return pass[static_cast<size_t>(to)] ? to : -1;
		}
		return -1;
	}
	return spd::game::com::watabou::utils::PathFinder::getStep(
		ch.pos, to, findPassable(ch, pass, visible, chars));
}

// Java: public static int flee(Char ch, int from, boolean[] pass,
//         boolean[] visible, boolean chars) (:1079-1094)
int Dungeon::flee(actors::Char& ch, int from,
                  spd::game::com::watabou::utils::BoolArray& pass,
                  spd::game::com::watabou::utils::BoolArray& visible,
                  bool chars) {
	spd::game::com::watabou::utils::BoolArray& passable =
		findPassable(ch, pass, visible, false, true);
	if (ch.pos < 0 || static_cast<size_t>(ch.pos) >= passable.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
			"Dungeon::flee(): ch.pos %d is outside the level", ch.pos);
	}
	passable[static_cast<size_t>(ch.pos)] = 1;

	// chars affected by terror have a shorter lookahead and can't approach
	// the fear source
	const bool canApproachFromPos =
		ch.buff(TERROR) == nullptr && ch.buff(DREAD) == nullptr;
	const int lookahead = canApproachFromPos ? 8 : 4;
	int step = spd::game::com::watabou::utils::PathFinder::getStepBack(
		ch.pos, from, lookahead, passable, canApproachFromPos);

	// only consider chars impassable if our retreat step runs into them
	while (step != -1 && actors::Actor::findChar(step) != nullptr && chars) {
		passable[static_cast<size_t>(step)] = 0;
		step = spd::game::com::watabou::utils::PathFinder::getStepBack(
			ch.pos, from, lookahead, passable, canApproachFromPos);
	}
	return step;
}

// ---------------------------------------------------------------------------
// Limited-drop helpers (:529-599) -- fully ported.
// ---------------------------------------------------------------------------

// Java: public static boolean posNeeded() (:529-543)
bool Dungeon::posNeeded() {
	// 2 POS each floor set
	const int posLeftThisSet =
		2 - (LimitedDrops::STRENGTH_POTIONS.count - (depth / 5) * 2);
	if (posLeftThisSet <= 0) return false;

	const int floorThisSet = depth % 5;

	// pos drops every two floors, (numbers 1-2, and 3-4) with a 50% chance for
	// the earlier one each time.
	int targetPOSLeft = 2 - floorThisSet / 2;
	if (floorThisSet % 2 == 1 &&
	    spd::game::com::watabou::utils::Random::Int(2) == 0) {
		targetPOSLeft--;
	}

	return targetPOSLeft < posLeftThisSet;
}

// Java: public static boolean souNeeded() (:545-554)
bool Dungeon::souNeeded() {
	// 3 SOU each floor set
	const int souLeftThisSet =
		3 - (LimitedDrops::UPGRADE_SCROLLS.count - (depth / 5) * 3);
	if (souLeftThisSet <= 0) return false;

	const int floorThisSet = depth % 5;
	// chance is floors left / scrolls left
	return spd::game::com::watabou::utils::Random::Int(5 - floorThisSet) <
	       souLeftThisSet;
}

// Java: public static boolean asNeeded() (:556-564)
bool Dungeon::asNeeded() {
	// 1 AS each floor set
	const int asLeftThisSet =
		1 - (LimitedDrops::ARCANE_STYLI.count - (depth / 5));
	if (asLeftThisSet <= 0) return false;

	const int floorThisSet = depth % 5;
	// chance is floors left / scrolls left
	return spd::game::com::watabou::utils::Random::Int(5 - floorThisSet) <
	       asLeftThisSet;
}

// Java: public static boolean enchStoneNeeded() (:566-577)
bool Dungeon::enchStoneNeeded() {
	// 1 enchantment stone, spawns on chapter 2 or 3
	if (!LimitedDrops::ENCH_STONE.dropped()) {
		const int region = 1 + depth / 5;
		if (region > 1) {
			int floorsVisited = depth - 5;
			if (floorsVisited > 4) floorsVisited--;  // skip floor 10
			// 1/8 chance each floor
			return spd::game::com::watabou::utils::Random::Int(9 - floorsVisited) ==
			       0;
		}
	}
	return false;
}

// Java: public static boolean intStoneNeeded() (:579-582)
bool Dungeon::intStoneNeeded() {
	// one stone on floors 1-3
	return depth < 5 && !LimitedDrops::INT_STONE.dropped() &&
	       spd::game::com::watabou::utils::Random::Int(4 - depth) == 0;
}

// Java: public static boolean trinketCataNeeded() (:584-587)
bool Dungeon::trinketCataNeeded() {
	// one trinket catalyst on floors 1-3
	return depth < 5 && !LimitedDrops::TRINKET_CATA.dropped() &&
	       spd::game::com::watabou::utils::Random::Int(4 - depth) == 0;
}

// Java: public static boolean labRoomNeeded() (:589-599)
bool Dungeon::labRoomNeeded() {
	// one laboratory each floor set, in floor 3 or 4, 1/2 chance each floor
	const int region = 1 + depth / 5;
	if (region > LimitedDrops::LAB_ROOM.count) {
		const int floorThisRegion = depth % 5;
		if (floorThisRegion >= 4 ||
		    (floorThisRegion == 3 &&
		     spd::game::com::watabou::utils::Random::Int(2) == 0)) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Save/load stubs (:624-870)
// ---------------------------------------------------------------------------

void Dungeon::saveGame(int save) {
	(void)save;
	unportedMethod("Dungeon::saveGame",
	               "Hero, items, quickslot, notes, badges, Game and FileUtils");
}

void Dungeon::saveLevel(int save) {
	(void)save;
	unportedMethod("Dungeon::saveLevel", "Level, Game and FileUtils");
}

void Dungeon::saveAll() {
	unportedMethod("Dungeon::saveAll", "Hero, Actor::fixTime and FileUtils");
}

void Dungeon::loadGame(int save) {
	(void)save;
	unportedMethod("Dungeon::loadGame",
	               "Hero, items, notes, badges and FileUtils");
}

void Dungeon::loadGame(int save, bool fullLoad) {
	(void)save;
	(void)fullLoad;
	unportedMethod("Dungeon::loadGame",
	               "Hero, items, notes, badges and FileUtils");
}

spd::Ref<levels::Level> Dungeon::loadLevel(int save) {
	(void)save;
	unportedMethod("Dungeon::loadLevel", "Level, Game and FileUtils");
}

void Dungeon::deleteGame(int save, bool deleteLevels) {
	(void)save;
	(void)deleteLevels;
	unportedMethod("Dungeon::deleteGame", "GamesInProgress and FileUtils");
}

void Dungeon::preview() {
	// Java takes (GamesInProgress.Info info, Bundle bundle); Info is unported,
	// so the parameter is reduced to nothing (same policy as
	// Statistics::preview).
	unportedMethod("Dungeon::preview",
	               "GamesInProgress::Info, Hero::preview and Statistics");
}

// ---------------------------------------------------------------------------
// observe (:897-1022) -- the sight bookkeeping, ported
// ---------------------------------------------------------------------------

namespace {

// TEST SEAM: see Dungeon.h. When installed it replaces the body below (kept
// so tests that exercise callers of observe() can count the calls without
// needing a live hero); nullptr runs the ported body.
Dungeon::ObserveHook g_observeHook = nullptr;

// Dotted buff names this body asks about, the -fno-rtti class identity
// (Buff.h's rule).
const char* const BLINDNESS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const SHADOWS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows";
const char* const MAGICAL_SIGHT =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight";
const char* const AWARENESS =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";

// Java's per-row union
//   BArray.or( level.visited, level.heroFOV, pos, width, level.visited );
// repeated over the dist box (Dungeon.java:926-933 and every reveal branch).
// The offset/length overload documents that result may alias its input.
void revealBox(int center, int dist) {
	levels::Level& level = *Dungeon::level;
	const int x = center % level.width();
	const int y = center / level.width();
	const int l = std::max(0, x - dist);
	const int r = std::min(x + dist, level.width() - 1);
	const int t = std::max(0, y - dist);
	const int b = std::min(y + dist, level.height() - 1);
	const int width = r - l + 1;
	int pos = l + t * level.width();
	for (int i = t; i <= b; i++) {
		BArray::or_(level.visited, level.heroFOV, pos, width, level.visited);
		pos += level.width();
	}
}

// Java: level.updateFieldOfView( hero, level.heroFOV ) (Dungeon.java:915), for
// the hero. The ported Level::updateFieldOfView refuses when the char is the
// hero because its hero-only sight family (FARSIGHT/EyeOfNewt range,
// MindVision/MagicalSight sense radius) is unported (Level.cpp:1718-1723), so
// the BASE sight cast is mirrored here.
//
// SEAM(Wave 38 D): when Level's hero branch is ported, delete this helper and
// call Level::updateFieldOfView again.
void updateHeroFieldOfView() {
	levels::Level& level = *Dungeon::level;
	actors::hero::Hero& hero = *Dungeon::hero;
	const bool sighted = hero.buff(BLINDNESS) == nullptr &&
	                     hero.buff(SHADOWS) == nullptr && hero.isAlive();
	if (sighted) {
		const int cx = hero.pos % level.width();
		const int cy = hero.pos / level.width();
		mechanics::ShadowCaster::castShadow(
			cx, cy, level.width(), level.heroFOV, level.losBlocking,
			spd::Math::round(static_cast<float>(hero.viewDistance)));
	} else {
		BArray::setFalse(level.heroFOV);
	}
}

}  // namespace

void Dungeon::setObserveHookForTest(ObserveHook hook) {
	g_observeHook = hook;
}

// Java (:897-906): the sight radius, widened by the FARSIGHT talent and
// MagicalSight, then observe(dist+1).
void Dungeon::observe() {
	if (g_observeHook != nullptr) {
		g_observeHook();
		return;
	}
	if (hero == nullptr) {
		// Java NPEs at Dungeon.hero.viewDistance. The port refuses loudly
		// instead of dereferencing a null Ref (pinned by
		// tests/dungeon/test_dungeon_fatal.cpp); the live game always has a
		// hero here.
		spd::throwJavaException("NullPointerException",
		                        "Dungeon::observe(): Dungeon.hero is null");
	}

	int dist = std::max(static_cast<int>(hero->viewDistance), 8);
	dist = static_cast<int>(
		static_cast<float>(dist) *
		(1.0f + 0.25f *
		            static_cast<float>(
		                hero->pointsInTalent(actors::hero::Talent::FARSIGHT))));

	if (hero->buff(MAGICAL_SIGHT) != nullptr) {
		dist = std::max(dist,
		                static_cast<int>(actors::buffs::MagicalSight::DISTANCE));
	}

	observe(dist + 1);
}

// Java (:908-1022).
void Dungeon::observe(int dist) {
	if (level == nullptr) {
		// Java (:911-913): nothing to observe without a level.
		return;
	}
	if (hero == nullptr) {
		// Java NPEs at hero.pos / updateFieldOfView(hero, ...).
		spd::throwJavaException(
			"NullPointerException",
			"Dungeon::observe(int): Dungeon.hero is null");
	}

	updateHeroFieldOfView();
	// Java's hero.fieldOfView IS Dungeon.level.heroFOV (one array). The port's
	// BoolArray is a value, so re-alias the hero's copy after the refresh.
	hero->fieldOfView = level->heroFOV;

	// left, right, top, bottom box and the visited union (:923-933).
	revealBox(hero->pos, dist);

	// always visit adjacent tiles, even if they aren't seen (:935-939).
	for (const int32_t i : spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int at = hero->pos + i;
		if (at >= 0 && at < level->length()) {
			level->visited[static_cast<size_t>(at)] = 1;
		}
	}

	// GameScene.updateFog( l, t, width, height ) -- rendering only, no state;
	// GameScene has no fog layer in the port.

	// Java's remaining reveals, each a documented seam (the same policy as
	// Level::updateFieldOfView's hero branch):
	//   * MindVision / DivineSense tracker mob reveal (:942-958) -- needs the
	//     Mimic.stealthy() downcast and GameScene.updateFog;
	//   * TalismanOfForesight CharAwareness/HeapAwareness (:976-991) -- the
	//     nested buffs' charID/pos/depth plus GameScene.updateFog;
	//   * RevealedArea (:993-1001) -- same;
	//   * WandOfWarding.Ward / WandOfRegrowth.Lotus / SpiritHawk.HawkAlly /
	//     PowerOfMany.PowerBuff (:1003-1021) -- type checks over actor
	//     subclasses and GameScene.updateFog.
	// The Awareness heap reveal is representable and ported here (:960-974):
	// Java unions three width-3 rows around the heap, i.e. a 3x3 box (the
	// radius-2 argument is only GameScene.updateFog's visual radius).
	if (hero->buff(AWARENESS) != nullptr) {
		const spd::ArrayList<spd::Ref<items::Heap>> heaps =
			level->heaps.valueList();
		for (const spd::Ref<items::Heap>& h : heaps) {
			if (h == nullptr) continue;
			revealBox(h->pos, 1);
		}
	}

	// GameScene.afterObserve() -- UI only (no state).
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
