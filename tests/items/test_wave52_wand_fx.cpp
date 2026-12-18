// SPD-MCU -- Wave 52 lane B tests: the wands' real staffFx(StaffParticle&)
// overrides, the MagesStaff imbue selector and RunicBlade's duelist ability.
//
// WHAT THIS PINS
//  1. Two wand particle stylings (Java WandOfFireblast :284-291,
//     WandOfFrost :157-166): the spawned particle's colour, alpha, speed,
//     acceleration and scatter match the Java constants, and the base
//     Wand::staffFx additive colour path is replaced by each wand's own.
//  2. MagesStaff::ItemSelector (Java :405-486), the named port of the
//     anonymous WndBag.ItemSelector: textPrompt is non-empty, preferredBag is
//     the MagicalHolster registry entry, and itemSelectable accepts a Wand
//     subclass but rejects a plain item and null.
//  3. RunicBlade::duelistAbility (Java :63-104): the ability attaches
//     RunicSlashTracker with boost = 3 + 0.5*buffedLvl() before the attack,
//     attacks with infinite accuracy, then detaches the tracker and returns
//     belongings.abilityWeapon. The boost is read through a Hero spy's
//     attack() override because the tracker is gone afterwards.
//
// SEAMS (documented, not exercised here)
//  * The hero-sprite attack animation is inlined (no sprite in the headless
//    harness), the Sai::comboStrikeAbility precedent.
//  * ItemSelector::onSelect opens a WndOptions; only the pure decisions are
//    pinned here.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFireblast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace melee = items::weapon::melee;
namespace wands = items::wands;
namespace levels = spdn::levels;
namespace noosa = spd::game::com::watabou::noosa;
namespace particles = noosa::particles;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

const char* const kRunicSlashTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RunicBlade$RunicSlashTracker";
const char* const kMagicalHolster =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";

// ---------------------------------------------------------------------------
// 1. Wand staffFx particle styling
// ---------------------------------------------------------------------------

// Spawns one particle through the staff factory and returns it.
melee::MagesStaff::StaffParticle* spawnParticle(
	melee::MagesStaff& staff, particles::Emitter& emitter, float x, float y) {
	melee::MagesStaff::StaffParticleFactory factory(staff);
	factory.emit(emitter, 0, x, y);
	const spd::Ref<noosa::Gizmo> member = emitter.get(0);
	if (member == nullptr) return nullptr;
	return static_cast<melee::MagesStaff::StaffParticle*>(member.get());
}

void testWandParticles() {
	// WandOfFireblast (Java :284-291): orange, half transparent, accelerating
	// upward, jittered around the spawn point.
	{
		const spd::Ref<wands::WandOfFireblast> wand =
			spd::makeRef<wands::WandOfFireblast>();
		melee::MagesStaff staff(wand);
		particles::Emitter emitter;
		melee::MagesStaff::StaffParticle* const particle =
			spawnParticle(staff, emitter, 5.0f, 6.0f);
		check(particle != nullptr, "fireblast spawns a staff particle");
		if (particle != nullptr) {
			checkNear(particle->am, 0.5f, "fireblast alpha is 0.5");
			checkNear(particle->rm, 0.0f,
			          "fireblast uses the additive colour path");
			checkNear(particle->ra, static_cast<float>(0xEE) / 255.0f,
			          "fireblast red is 0xEE");
			checkNear(particle->ga, static_cast<float>(0x77) / 255.0f,
			          "fireblast green is 0x77");
			checkNear(particle->ba, static_cast<float>(0x22) / 255.0f,
			          "fireblast blue is 0x22");
			checkNear(particle->acc.x, 0.0f,
			          "fireblast has no horizontal acceleration");
			checkNear(particle->acc.y, -40.0f,
			          "fireblast accelerates upward");
			check(std::fabs(particle->x - 5.0f) <= 1.5f &&
			          std::fabs(particle->y - 6.0f) <= 1.5f,
			      "fireblast shuffles within 1.5 of the spawn point");
		}
	}

	// WandOfFrost (Java :157-166): ice blue, speed 2 at a random angle, a
	// slight downward acceleration and a radiate step of at most 1.
	{
		const spd::Ref<wands::WandOfFrost> wand =
			spd::makeRef<wands::WandOfFrost>();
		melee::MagesStaff staff(wand);
		particles::Emitter emitter;
		melee::MagesStaff::StaffParticle* const particle =
			spawnParticle(staff, emitter, 5.0f, 6.0f);
		check(particle != nullptr, "frost spawns a staff particle");
		if (particle != nullptr) {
			checkNear(particle->am, 0.6f, "frost alpha is 0.6");
			checkNear(particle->ra, static_cast<float>(0x88) / 255.0f,
			          "frost red is 0x88");
			checkNear(particle->ga, static_cast<float>(0xCC) / 255.0f,
			          "frost green is 0xCC");
			checkNear(particle->ba, 1.0f, "frost blue is 0xFF");
			checkNear(particle->speed.length(), 2.0f,
			          "frost speed has length 2");
			checkNear(particle->acc.x, 0.0f,
			          "frost has no horizontal acceleration");
			checkNear(particle->acc.y, 1.0f,
			          "frost accelerates slightly downward");
			const float dx = particle->x - 5.0f;
			const float dy = particle->y - 6.0f;
			const float dist = std::sqrt(dx * dx + dy * dy);
			check(dist >= 0.0f && dist <= 1.0f + 1e-4f,
			      "frost radiates at most 1 from the spawn point");
		}
	}
}

// ---------------------------------------------------------------------------
// 2. MagesStaff::ItemSelector
// ---------------------------------------------------------------------------
void testImbueSelector() {
	melee::MagesStaff staff;
	melee::MagesStaff::ItemSelector selector(staff);

	check(selector.itemSelectable(
	          spd::makeRef<wands::WandOfMagicMissile>()),
	      "the imbue selector accepts a Wand");
	check(selector.itemSelectable(spd::makeRef<wands::WandOfFrost>()),
	      "the imbue selector accepts another Wand subclass");
	check(!selector.itemSelectable(spd::makeRef<items::Item>()),
	      "the imbue selector rejects a non-wand item");
	check(!selector.itemSelectable(nullptr),
	      "the imbue selector rejects null");

	check(!selector.textPrompt().empty(),
	      "the imbue selector has a prompt");
	// Constructing the holster anchors its translation unit: the core is a
	// static library, so the registry only has an entry for a class whose
	// object file something references.
	const spd::Ref<items::bags::MagicalHolster> holster =
		spd::makeRef<items::bags::MagicalHolster>();
	check(holster != nullptr, "the MagicalHolster constructs");
	check(selector.preferredBag() == spd::findClass(kMagicalHolster),
	      "the imbue selector prefers the MagicalHolster");
}

// ---------------------------------------------------------------------------
// 3. RunicBlade::duelistAbility
// ---------------------------------------------------------------------------

namespace spd_test_world {

class Wave52TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave52TestLevel";
	}
};

class Wave52TestChar : public actors::Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.Wave52TestChar";
	}
};

// Records the RunicSlashTracker's boost at attack time: the ability detaches
// the tracker before returning, so this is the only synchronous observation.
class Wave52SpyHero : public heroes::Hero {
public:
	float runicBoost = -1.0f;
	bool sawRunicTracker = false;
	int attackCalls = 0;

	bool attack(actors::Char* enemy, float dmgMulti, float dmgBonus,
	            float accMulti) override {
		const spd::Ref<actors::buffs::Buff> tracker =
			buff(kRunicSlashTracker);
		if (tracker != nullptr) {
			sawRunicTracker = true;
			runicBoost =
				static_cast<melee::RunicBlade::RunicSlashTracker*>(tracker.get())
					->boost;
		}
		++attackCalls;
		return Hero::attack(enemy, dmgMulti, dmgBonus, accMulti);
	}
};

// Exposes the protected ability to the test.
class Wave52ProbeRunicBlade : public melee::RunicBlade {
public:
	using melee::RunicBlade::duelistAbility;
};

struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;
	int32_t oldDepth = 0;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

spd::Ref<Wave52TestLevel> installLevel() {
	const spd::Ref<Wave52TestLevel> level =
		spd::makeRef<Wave52TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

}  // namespace spd_test_world

void testRunicAbility() {
	using namespace spd_test_world;

	WorldScope world;
	installLevel();
	const spd::Ref<Wave52SpyHero> hero = spd::makeRef<Wave52SpyHero>();
	hero->pos = 24;
	hero->HP = 40;
	hero->HT = 40;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);

	const spd::Ref<Wave52TestChar> enemy = spd::makeRef<Wave52TestChar>();
	enemy->pos = 25;
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);
	spdn::Dungeon::level->heroFOV[25] = 1;

	const spd::Ref<Wave52ProbeRunicBlade> blade =
		spd::makeRef<Wave52ProbeRunicBlade>();
	checkEq(blade->buffedLvl(), 0, "a fresh runic blade is +0");

	blade->duelistAbility(hero.get(), 25);

	check(hero->sawRunicTracker,
	      "the ability attaches RunicSlashTracker before the attack");
	checkNear(hero->runicBoost, 3.0f,
	          "the +0 tracker boost is 3");
	checkEq(hero->attackCalls, 1, "the ability attacks once");
	check(hero->buff(kRunicSlashTracker) == nullptr,
	      "the tracker is detached after the ability");
	check(hero->belongings.abilityWeapon == nullptr,
	      "the ability weapon is returned after the ability");

	// A +2 blade raises the boost by 0.5 per level.
	blade->level(2);
	checkEq(blade->buffedLvl(), 2, "the blade is +2");
	blade->duelistAbility(hero.get(), 25);
	checkNear(hero->runicBoost, 4.0f, "the +2 tracker boost is 4");
	checkEq(hero->attackCalls, 2, "the second ability attacks once more");
}

}  // namespace

int main() {
	testWandParticles();
	testImbueSelector();
	testRunicAbility();

	if (g_failures != 0) {
		std::fprintf(stderr, "wave52_wand_fx: %d of %d checks FAILED\n",
		             g_failures, g_checks);
		return 1;
	}
	std::printf("wave52_wand_fx: all %d checks passed\n", g_checks);
	return 0;
}
