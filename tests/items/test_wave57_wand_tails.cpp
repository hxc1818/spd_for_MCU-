// SPD-MCU -- Wave 57 lane A tests: the wand tails.
//
// WHAT THIS PINS
//  1. Wand.Charger's -fno-rtti identity: its javaClassName is the Java binary
//     name "...Wand$Charger", isInstanceOf walks to Buff (and nothing else),
//     and an attached Charger is found by Char::buff()/Char::buffs() under that
//     name -- the lookup WandOfMagicMissile's body does with
//     `curUser.buffs(Wand.Charger.class)`.
//  2. WandOfMagicMissile::onZap(Ballistica) end to end: the bolt collides with
//     the target char, the zap damages it inside [min,max], spends no wand
//     charge itself (wandUsed does), and applies MagicCharge at the wand's
//     buffed level because the hero carries a lower-level wand's Charger. The
//     empty-cell branch reaches Level::pressCell without aborting.
//  3. WandOfMagicMissile::onHit: every other Wand.Charger on the attacker gains
//     half a charge (0.5 * procChanceMultiplier), and the wand's own Charger
//     gains nothing.
//  4. The Ballistica is threaded through the base signature: a Wand* pointing
//     at a WandOfMagicMissile dispatches into the concrete onZap(bolt) (the
//     Wand::PlaceHolder override is an empty body through the same signature).
//
// Everything is driven headlessly: no sprite exists, so the sprite burst and
// SpellSprite.show are skipped exactly as the port does.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Rule order: java_string/java_list before java_math.
#include "compat/java_string.h"
#include "compat/java_list.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace wands = spdn::items::wands;
namespace wu = spd::game::com::watabou::utils;

const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kCharger =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";
const char* const kMagicCharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfMagicMissile$MagicCharge";
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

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
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures (the WandOfMagicMissile test's shapes)
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor (duplicated in every suite
// because check_includes forbids `../` includes).
class Wand57TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wand57TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A plain Char that only exists so Actor.findChar() can report its cell.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wand57TestChar";
	}
	bool act() override { return false; }
};

// Item::curUser is protected; this subclass is the test seam (the
// WandOfMagicMissile test's Probe precedent).
class WandProbe : public wands::WandOfMagicMissile {
public:
	static void setCurUser(actors::hero::Hero* hero) { curUser = hero; }
	static void clearCurUser() { curUser = nullptr; }
};

spd::Ref<Wand57TestLevel> g_level;
spd::Ref<heroes::Hero> g_hero;
actors::Char* g_heroChar = nullptr;

actors::Char* heroProvider() {
	return g_heroChar;
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	WandProbe::clearCurUser();
	g_hero = nullptr;
	g_heroChar = nullptr;
	g_level = nullptr;
	wu::Random::resetGenerators();
}

void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wand57TestLevel>();
	g_level->open(13, 9);
	// discoverable is allocated lazily by cleanWalls() in the game; the wand
	// tests index it directly.
	g_level->discoverable.assign(g_level->length(), 0);
	spdn::Dungeon::level = g_level;
}

int cell(int x, int y) {
	return x + y * 13;
}

spd::Ref<heroes::Hero> installHero(int x, int y) {
	g_hero = spd::makeRef<heroes::Hero>();
	g_hero->pos = cell(x, y);
	spdn::Dungeon::hero = g_hero;
	g_heroChar = g_hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	WandProbe::setCurUser(g_hero.get());
	return g_hero;
}

// ---------------------------------------------------------------------------
// 1. Wand.Charger identity
// ---------------------------------------------------------------------------
void testChargerIdentity() {
	openLevel();
	const spd::Ref<heroes::Hero> hero = installHero(2, 4);

	wands::WandOfMagicMissile wand;
	const spd::Ref<wands::Wand::Charger> charger =
		spd::makeRef<wands::Wand::Charger>(wand);

	// Java: Wand.Charger is a member class of Wand, so its binary name keeps
	// the '$'.
	checkStr(charger->javaClassName(), kCharger, "Charger javaClassName");
	check(charger->isInstanceOf(kCharger), "Charger isInstanceOf itself");
	check(charger->isInstanceOf(kBuff), "Charger isInstanceOf Buff");
	check(!charger->isInstanceOf(kWand), "Charger is not a Wand");
	check(!charger->isInstanceOf(kMagicCharge),
	      "Charger is not a MagicCharge");

	check(charger->messageClass() != nullptr &&
	          std::strcmp(charger->messageClass()->name, kCharger) == 0,
	      "Charger messageClass name");
	check(charger->messageClass()->superclass != nullptr &&
	          std::strcmp(charger->messageClass()->superclass->name, kBuff) ==
	              0,
	      "Charger messageClass links to Buff");

	// The Java lookups the wand bodies use: buffs(Wand.Charger.class) and
	// buff(Wand.Charger.class).
	check(charger->attachTo(*hero), "the Charger attaches to the hero");
	check(hero->buff(kCharger) == charger,
	      "Char::buff finds the attached Charger by name");
	check(hero->buffs(kCharger).contains(charger),
	      "Char::buffs finds the attached Charger by name");
	checkEq(hero->buffs(kCharger).size(), 1, "exactly one Charger is attached");
	check(&charger->wand() == &wand, "Charger::wand is its enclosing wand");
	charger->detach();
}

// ---------------------------------------------------------------------------
// 2. WandOfMagicMissile::onZap
// ---------------------------------------------------------------------------
void testMagicMissileZap() {
	openLevel();
	const spd::Ref<heroes::Hero> hero = installHero(2, 4);

	const spd::Ref<TestChar> target = spd::makeRef<TestChar>();
	target->pos = cell(4, 4);
	target->HT = 100;
	target->HP = 100;
	actors::Actor::add(target);

	// A lower-level wand carrying a Charger on the hero is what triggers the
	// MagicCharge application loop (Java :67-73).
	const spd::Ref<wands::WandOfMagicMissile> lower =
		spd::makeRef<wands::WandOfMagicMissile>();
	lower->curCharges = 0;
	lower->maxCharges = 1;
	lower->charge(hero.get());

	wands::WandOfMagicMissile wand;
	wand.level(2);
	checkEq(wand.maxCharges, 5, "level 2 refreshes maxCharges");
	const int chargesBefore = wand.curCharges;
	const int hpBefore = target->HP;

	const mechanics::Ballistica bolt(hero->pos, target->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	check(bolt.collisionPos.has_value(), "the bolt has a collision cell");
	if (bolt.collisionPos.has_value()) {
		checkEq(*bolt.collisionPos, target->pos,
		        "the bolt collides with the target char");
	}

	// Through the base pointer: proves Wand::onZap(Ballistica) dispatches to
	// the concrete override.
	wands::Wand* const base = &wand;
	base->onZap(bolt);

	const int dealt = hpBefore - target->HP;
	check(dealt > 0, "the zap damages the target");
	check(dealt >= wand.min() && dealt <= wand.max(),
	      "the damage lies in the wand's [min,max]");
	checkEq(wand.curCharges, chargesBefore,
	        "onZap itself spends no wand charge (wandUsed does)");

	const spd::Ref<buffs::Buff> chargeBuff = hero->buff(kMagicCharge);
	check(chargeBuff != nullptr, "MagicCharge was applied to the hero");
	if (chargeBuff != nullptr) {
		wands::WandOfMagicMissile::MagicCharge* const magicCharge =
			static_cast<wands::WandOfMagicMissile::MagicCharge*>(
				chargeBuff.get());
		checkEq(magicCharge->level(), 2,
		        "MagicCharge takes the wand's buffed level");
		check(magicCharge->wandJustApplied() == &wand,
		      "MagicCharge remembers the wand that applied it");
		check(magicCharge->wandJustApplied() == nullptr,
		      "wandJustApplied reads once");
	}

	// The empty-cell branch: Dungeon.level.pressCell on plain floor.
	const mechanics::Ballistica emptyBolt(cell(10, 4), cell(11, 4),
	                                      mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfMagicMissile emptyWand;
	emptyWand.onZap(emptyBolt);
	check(true, "an empty-cell zap reaches Level::pressCell without abort");

	lower->stopCharging();
}

// ---------------------------------------------------------------------------
// 3. WandOfMagicMissile::onHit
// ---------------------------------------------------------------------------
void testMagicMissileOnHit() {
	openLevel();
	const spd::Ref<heroes::Hero> hero = installHero(2, 4);

	wands::WandOfMagicMissile wand;
	wands::WandOfMagicMissile other;
	other.curCharges = 0;
	other.partialCharge = 0.0f;
	wand.charge(hero.get());
	other.charge(hero.get());

	wand.onHit(hero.get(), nullptr, 0);

	// procChanceMultiplier is 1 without EmpoweredStrikeTracker, so the other
	// charger gains exactly half a charge.
	checkNear(other.partialCharge, 0.5f,
	          "the other wand's Charger gains half a charge");
	checkNear(wand.partialCharge, 0.0f,
	          "the wand's own Charger gains nothing");

	// Detach before the stack wands die; the Chargers hold raw Wand pointers.
	wand.stopCharging();
	other.stopCharging();
}

// ---------------------------------------------------------------------------
// 4. The threaded signature on the base
// ---------------------------------------------------------------------------
void testThreadedSignature() {
	openLevel();
	(void)installHero(2, 4);

	// The PlaceHolder's Java onZap(Ballistica) is an empty body; it now
	// overrides the same signature.
	wands::Wand::PlaceHolder placeholder;
	const mechanics::Ballistica bolt(cell(2, 4), cell(4, 4),
	                                 mechanics::Ballistica::MAGIC_BOLT);
	placeholder.onZap(bolt);
	check(true, "PlaceHolder::onZap(Ballistica) is a no-op");
}

}  // namespace

int main() {
	testChargerIdentity();
	testMagicMissileZap();
	testMagicMissileOnHit();
	testThreadedSignature();

	if (g_failures == 0) {
		std::printf("test_wave57_wand_tails: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave57_wand_tails: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
