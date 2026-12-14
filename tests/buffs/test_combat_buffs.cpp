// Behaviour tests for the combat/DOT/shield buff batch: Bleeding, Corrosion,
// Corruption, Ooze, Poison, ShieldBuff, Barrier and Healing.
//
// Plain checks and a nonzero exit, like every suite here.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace levels = game::levels;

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

std::shared_ptr<actors::BuffTestChar> newChar() {
	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = 100;
	ch->HT = 100;
	return ch;
}

void testPoison() {
	const auto ch = newChar();
	const auto p = std::make_shared<buffs::Poison>();
	// Java's null-sprite quirk: attachTo reports false although it attached.
	check(!p->attachTo(*ch), "Poison::attachTo returns false with no sprite");
	check(ch->buff(p->javaClassName()) != nullptr, "Poison is attached");

	p->set(6.0f);
	p->set(3.0f);
	check(p->iconTextDisplay() == spd::String("6"),
	      "set keeps the longer time");

	const int before = ch->HP;
	p->act();
	checkInt(ch->HP, before - ((int)((6.0f - 1.0f) / 3.0f) + 1),
	         "Poison::act damage from remaining duration");

	// (int)ceil(left) turns of i/3+1, with left now 5.
	int want = 0;
	for (int i = 5; i > 0; i--) want += i / 3 + 1;
	checkInt(p->totalIncomingDMG(), want, "Poison totalIncomingDMG");
}

void testOoze() {
	game::Dungeon::depth = 0;
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(5, 5);
	game::Dungeon::level = level;

	const auto ch = newChar();
	ch->pos = 0;
	const auto o = std::make_shared<buffs::Ooze>();
	o->attachTo(*ch);
	o->set(4.0f);

	const int before = ch->HP;
	o->act();  // acted=false: no wash; depth 0 and (int)4 % 2 == 0 -> 1 dmg
	checkInt(ch->HP, before - 1, "Ooze damages on an even turn");
	o->act();  // depth 0 and (int)3 % 2 == 1 -> no damage
	checkInt(ch->HP, before - 1, "Ooze skips an odd turn");
}

void testCorrosion() {
	const auto ch = newChar();
	const auto c = std::make_shared<buffs::Corrosion>();
	c->attachTo(*ch);
	c->set(3.0f, 2);
	c->set(1.0f, 1);
	c->extend(1.0f);
	c->act();
	checkInt(ch->HP, 98, "Corrosion first tick damages for 2");
	// damage was at the depth threshold, so it grows by 0.5 and the next
	// tick still truncates to 2.
	c->act();
	checkInt(ch->HP, 96, "Corrosion keeps ticking while damage grows");
}

void testBleeding() {
	const auto ch = newChar();
	const auto b = std::make_shared<buffs::Bleeding>();
	b->attachTo(*ch);
	// Fixed level path: set() draws, so pin the generator.
	spd::game::com::watabou::utils::Random::resetGenerators();
	spd::game::com::watabou::utils::Random::pushGenerator(42);
	b->set(20.0f);
	check(b->level() > 0.0f, "Bleeding level set");
	checkInt(ch->incomingDOT(), b->totalIncomingDMG(),
	         "Bleeding feeds incomingDOT");

	// act() rolls the level down and eventually detaches; run it dry.
	int guard = 0;
	while (ch->buff(b->javaClassName()) != nullptr && guard++ < 1000) {
		b->act();
	}
	check(guard < 1000, "Bleeding detaches once its level rounds to 0");
}

void testBarrier() {
	const auto ch = newChar();
	const auto b = std::make_shared<buffs::Barrier>();
	b->attachTo(*ch);
	b->setShield(5);
	b->setShield(3);  // setShield only raises
	checkInt(b->shielding(), 5, "setShield only raises the shield");
	b->incShield(15);
	checkInt(b->shielding(), 20, "incShield adds");
	checkInt(ch->shielding(), 20, "Char::shielding sees the barrier");

	b->act();  // partial = 1 -> absorb 1
	checkInt(b->shielding(), 19, "Barrier decays after enough partial loss");
	(void)ch->shielding();
	check(ch->needsShieldUpdate == false,
	      "shielding() consumed the needsShieldUpdate flag");
}

void testHealing() {
	const auto ch = newChar();
	ch->HP = 50;
	const auto h = std::make_shared<buffs::Healing>();
	h->attachTo(*ch);
	h->setHeal(10, 0.0f, 1);
	h->act();
	checkInt(ch->HP, 51, "Healing heals the flat amount");
	h->act();
	checkInt(ch->HP, 52, "Healing keeps healing");
}

void testCorruption() {
	const auto ch = newChar();
	const auto c = std::make_shared<buffs::Corruption>();
	c->attachTo(*ch);
	check(ch->alignment == actors::Char::Alignment::ALLY,
	      "AllyBuff flips alignment to ALLY");
	check(c->revivePersists, "AllyBuff sets revivePersists");
	c->act();
	checkInt(ch->HP, 99, "Corruption damages HT/100 per turn");
	checkInt(c->totalIncomingDMG(), 100, "Corruption DOT total is HT");
}

void testRegistry() {
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing",
	};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

}  // namespace

int main() {
	testPoison();
	testOoze();
	testCorrosion();
	testBleeding();
	testBarrier();
	testHealing();
	testCorruption();
	testRegistry();

	std::printf("combat buff tests: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
