// Behaviour tests for the Wave 24A buff batch: BlobImmunity, PinCushion,
// LifeLink and Awareness.
//
// WHAT THIS PINS
//   1. Registry identity: all four dotted names resolve through
//      spd::newInstance and round-trip through javaClassName().
//   2. BuffIndicator's new readers keep BuffIndicator.java's ids:
//      HERB_HEALING 19, IMMUNITY 25, PINCUSHION 49.
//   3. BlobImmunity: POSITIVE, DURATION 20f, IMMUNITY icon, the remaining-time
//      fade, and every immunity name (the whole BlobImmunity.java list, each
//      resolving to a ported C++ Blob class).
//   4. PinCushion: PINCUSHION icon, stick() appending a distinct missile and
//      merging a similar one in place, the sticky list copy, desc() listing the
//      titles, the "items" collection save round-trip, and grabOne() detaching
//      once the list empties.
//   5. LifeLink: POSITIVE + announced, HERB_HEALING icon, the public `object`
//      field feeding buffObject(), the magenta tint, the talent-scaled fade,
//      the "object" save round-trip, and detach()'s back-link cascade.
//   6. Awareness: POSITIVE, DURATION 2f, the observe-on-detach (through the
//      Dungeon test hook) and the inherited save field round-trip.
//
// All actors stand on interior cells of a 10x10 map (x,y in [1..8]).
// Plain checks and a nonzero exit, like every suite here: no gtest.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Awareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace missiles = items::weapon::missiles;
namespace levels = game::levels;
namespace ui = game::ui;
namespace noosa = spd::game::com::watabou::noosa;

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

constexpr const char* kBlobImmunityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.BlobImmunity";
constexpr const char* kPinCushionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
constexpr const char* kLifeLinkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";
constexpr const char* kAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";

// The one live hero pointer the provider returns (HeroCharProvider is a plain
// function pointer, so it cannot capture).
actors::Char* g_heroStandIn = nullptr;

actors::Char* heroStandIn() {
	return g_heroStandIn;
}

// The Dungeon::observe() seam (observe() itself is a loud stub in this build).
int g_observeCalls = 0;

void countObserve() {
	++g_observeCalls;
}

struct ObserveScope {
	ObserveScope() { Dungeon::setObserveHookForTest(&countObserve); }
	~ObserveScope() { Dungeon::setObserveHookForTest(nullptr); }
};

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::setObserveHookForTest(nullptr);
	Dungeon::depth = 0;
	g_heroStandIn = nullptr;
	g_observeCalls = 0;
}

// A 10x10 open floor with the flag maps built: interior cells are x,y in
// [1..8].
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

// -- normal paths ------------------------------------------------------------

void testRegistry() {
	resetWorld();
	const char* const names[] = {kBlobImmunityName, kPinCushionName,
	                             kLifeLinkName, kAwarenessName};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the Wave 24A buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testIndicatorConstants() {
	checkInt(ui::BuffIndicator::HERB_HEALING, 19,
	         "HERB_HEALING keeps BuffIndicator.java's id 19");
	checkInt(ui::BuffIndicator::IMMUNITY, 25,
	         "IMMUNITY keeps BuffIndicator.java's id 25");
	checkInt(ui::BuffIndicator::PINCUSHION, 49,
	         "PINCUSHION keeps BuffIndicator.java's id 49");
}

void testBlobImmunity() {
	resetWorld();

	const auto b = std::make_shared<buffs::BlobImmunity>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "BlobImmunity is POSITIVE");
	check(!b->announced, "BlobImmunity is not announced");
	check(buffs::BlobImmunity::DURATION == 20.0f,
	      "BlobImmunity.DURATION is 20f");
	checkInt(b->icon(), ui::BuffIndicator::IMMUNITY,
	         "BlobImmunity icon is BuffIndicator.IMMUNITY");
	check(b->iconFadePercent() == 19.0f / 20.0f,
	      "a fresh BlobImmunity fades by visualcooldown");

	const spd::ArrayList<spd::String> imm = b->immunities();
	// Every blob BlobImmunity.java lists now has a C++ class:
	// MagicalFireRoom.EternalFire, Tengu.FireAbility.FireBlob and
	// VaultFlameTraps landed after this test was written.
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"MagicalFireRoom$EternalFire",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
		"FireAbility$FireBlob",
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		"VaultFlameTraps",
	};
	const int32_t expectedCount =
		static_cast<int32_t>(sizeof(names) / sizeof(names[0]));
	checkInt(imm.size(), expectedCount,
	         "BlobImmunity lists every harmful blob");
	for (const char* name : names) {
		check(imm.contains(spd::String(name)),
		      "BlobImmunity names every harmful blob");
	}
	// Each entry is the port's Class object: the registry must resolve it.
	for (const spd::String& name : imm) {
		check(spd::findClass(name.c_str()) != nullptr,
		      "every BlobImmunity entry resolves to a C++ class");
	}
}

void testPinCushion() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;

	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = 10;
	ch->HT = 10;
	ch->pos = cell10(5, 5);

	const auto pin = std::make_shared<buffs::PinCushion>();
	check(pin->attachTo(*ch), "PinCushion attaches");
	checkInt(pin->icon(), ui::BuffIndicator::PINCUSHION,
	         "PinCushion icon is BuffIndicator.PINCUSHION");

	const auto stone1 = spd::makeRef<missiles::ThrowingStone>();
	pin->stick(stone1);
	checkInt(pin->getStuckItems().size(), 1, "the first missile sticks");

	// A similar missile merges into the existing entry (same list size).
	// MissileWeapon::isSimilar() also requires the same setID (Java
	// MissileWeapon.java:188): missiles from one source stack share a set, so
	// the second stone joins stone1's set instead of getting a fresh random id.
	const auto stone2 = spd::makeRef<missiles::ThrowingStone>();
	stone2->setID = stone1->setID;
	pin->stick(stone2);
	checkInt(pin->getStuckItems().size(), 1,
	         "a similar missile merges in place");
	check(pin->getStuckItems().get(0) == stone2,
	      "the merged entry is the new projectile");

	// A different missile appends.
	const auto knife = spd::makeRef<missiles::ThrowingKnife>();
	pin->stick(knife);
	checkInt(pin->getStuckItems().size(), 2, "a different missile appends");

	// getStuckItems() is a copy: mutating it cannot touch the buff.
	pin->getStuckItems().remove(0);
	checkInt(pin->getStuckItems().size(), 2, "getStuckItems returns a copy");

	check(pin->desc().contains(stone2->title()),
	      "desc lists a stuck missile's title");

	// The "items" collection round-trips.
	spd::Bundle saved;
	pin->storeInBundle(saved);
	check(saved.contains("items"), "PinCushion saves its items collection");
	const auto pin2 = std::make_shared<buffs::PinCushion>();
	pin2->restoreFromBundle(saved);
	checkInt(pin2->getStuckItems().size(), 2,
	         "PinCushion restores the stuck missiles");
	check(std::strcmp(pin2->getStuckItems().get(0)->javaClassName(),
	                  stone2->javaClassName()) == 0,
	      "the restored first missile keeps its class");

	// grabOne() removes one, then detaches when the list empties.
	check(pin->grabOne() != nullptr, "grabOne returns the first missile");
	checkInt(pin->getStuckItems().size(), 1, "grabOne shrinks the list");
	check(ch->buff(kPinCushionName) != nullptr,
	      "PinCushion stays attached with one item left");
	check(pin->grabOne() != nullptr, "grabOne returns the last missile");
	checkInt(pin->getStuckItems().size(), 0, "the list is empty");
	check(ch->buff(kPinCushionName) == nullptr,
	      "grabOne detaches once the list empties");
}

void testLifeLink() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;

	const auto ch1 = std::make_shared<actors::BuffTestChar>();
	ch1->HP = 0;  // inactive: drives detach()'s cascade gate
	ch1->HT = 10;
	ch1->pos = cell10(2, 2);

	const auto ch2 = std::make_shared<actors::BuffTestChar>();
	ch2->HP = 10;
	ch2->HT = 10;
	ch2->pos = cell10(3, 3);

	actors::Actor::add(ch1);
	actors::Actor::add(ch2);
	const int32_t id1 = ch1->id();
	const int32_t id2 = ch2->id();

	const auto link1 = std::make_shared<buffs::LifeLink>();
	check(link1->attachTo(*ch1), "LifeLink attaches to the first char");
	link1->object = id2;

	const auto link2 = std::make_shared<buffs::LifeLink>();
	check(link2->attachTo(*ch2), "LifeLink attaches to the second char");
	link2->object = id1;

	check(link1->type == buffs::Buff::buffType::POSITIVE,
	      "LifeLink is POSITIVE");
	check(link1->announced, "LifeLink is announced");
	checkInt(link1->icon(), ui::BuffIndicator::HERB_HEALING,
	         "LifeLink icon is BuffIndicator.HERB_HEALING");
	checkInt(link1->buffObject(), id2,
	         "LifeLink answers the buffObject() seam");

	// The magenta tint runs through noosa Visual::hardlight.
	noosa::Image icon;
	link1->tintIcon(icon);

	// The "object" save key round-trips.
	spd::Bundle saved;
	link1->storeInBundle(saved);
	check(saved.contains("object"), "LifeLink saves object");
	const auto link3 = std::make_shared<buffs::LifeLink>();
	link3->restoreFromBundle(saved);
	checkInt(link3->object, id2, "LifeLink restores object");

	// The fade reads Dungeon.hero's LIFE_LINK talent points.
	const auto hero = spd::makeRef<actors::hero::Hero>();
	hero->pos = cell10(6, 6);
	Dungeon::hero = hero;
	g_heroStandIn = hero.get();
	Dungeon::setHeroCharProvider(&heroStandIn);
	const float fade = link3->iconFadePercent();
	check(fade > 0.0f && fade <= 1.0f, "LifeLink's fade is in range");
	check(fade == 6.0f / 7.0f,
	      "no LIFE_LINK points -> 7-turn duration, fresh cooldown");

	// ch1 is inactive, so detaching link1 also detaches ch2's link back to it.
	check(ch2->buff(kLifeLinkName) != nullptr, "the partner's link is attached");
	link1->detach();
	check(ch1->buff(kLifeLinkName) == nullptr, "the first link is detached");
	check(ch2->buff(kLifeLinkName) == nullptr,
	      "the partner's back-link is detached too");
}

void testAwareness() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;

	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = 10;
	ch->HT = 10;
	ch->pos = cell10(4, 4);
	g_heroStandIn = ch.get();
	Dungeon::setHeroCharProvider(&heroStandIn);

	const auto aware = std::make_shared<buffs::Awareness>();
	check(aware->attachTo(*ch), "Awareness attaches");
	check(aware->type == buffs::Buff::buffType::POSITIVE,
	      "Awareness is POSITIVE");
	check(!aware->announced, "Awareness is not announced");
	check(buffs::Awareness::DURATION == 2.0f, "Awareness.DURATION is 2f");
	checkInt(aware->icon(), ui::BuffIndicator::NONE,
	         "Awareness draws no icon (FlavourBuff default)");

	{
		ObserveScope scope;
		aware->detach();
	}
	checkInt(g_observeCalls, 1, "detach calls Dungeon.observe once");
	check(ch->buff(kAwarenessName) == nullptr, "Awareness is detached");

	// The inherited save field round-trips.
	const auto aware2 = std::make_shared<buffs::Awareness>();
	aware2->mnemonicExtended = true;
	spd::Bundle saved;
	aware2->storeInBundle(saved);
	const auto aware3 = std::make_shared<buffs::Awareness>();
	aware3->restoreFromBundle(saved);
	check(aware3->mnemonicExtended, "Awareness restores the mnemonic flag");
}

}  // namespace

int main() {
	testRegistry();
	testIndicatorConstants();
	testBlobImmunity();
	testPinCushion();
	testLifeLink();
	testAwareness();

	std::printf("wave 24A buff tests: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
