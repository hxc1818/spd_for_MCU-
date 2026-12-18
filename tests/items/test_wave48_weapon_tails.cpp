// Wave 48 lane B tests: the weapon tail trackers, FloatingText's remaining
// gear sources, TargetHealthIndicator's fraction formatting and Explosive's
// pulse periods.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Sickle$HarvestBleedTracker: registered by its JVM binary name, a
//     FlavourBuff by identity, restores from a save through the registry, and
//     its inherited act() detaches it.
//  2. Kinetic$KineticTracker and Kinetic$ConservedDamage: the VFX priority,
//     the one-shot act(), the preserved-damage save key and its ceil.
//  3. FloatingText's Statue weapon source: a statue's own weapon answers the
//     hit/miss reason unwinding (the Java `attacker instanceof Statue`
//     branch), and a plain char contributes no weapon reason.
//  4. TargetHealthIndicator (through HealthBar): the fraction formatting
//     rounds UP to the nearest pixel, and the Char overload divides by
//     max(HP + shield, HT). target() keeps live chars only and update() hides
//     the bar with the sprite.
//  5. Explosive's pulse periods: BLACK at durability > 50, WARM (0.5) at
//     <= 50, HOT (0.25) at <= 10 -- the private tracker read through the same
//     save key the curse writes.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"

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
	if (std::fabs(got - want) > 1e-6f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave48 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {

// A bare Char for the buff/gear-source tests (the Wave47 pattern).
class Wave48TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.wave48.TestChar";
	}
};

}  // namespace actors

namespace items {
namespace weapon {
namespace melee {

// A weapon whose accuracy factor is fixed and observable, so a Statue's
// weapon source can be pinned without the unported enchantment family.
class Wave48TestWeapon : public WornShortsword {
public:
	float accuracy = 1.0f;

	float accuracyFactor(actors::Char* owner, actors::Char* target) override {
		(void)owner;
		(void)target;
		return accuracy;
	}
};

}  // namespace melee
}  // namespace weapon
}  // namespace items

namespace ui {

// Exposes HealthBar's protected colour blocks so the laid-out fraction each
// bar received can be read back.
class Wave48HealthProbe : public TargetHealthIndicator {
public:
	float hpWidth() const { return hp ? hp->scale.x : -1.0f; }
	float shieldWidth() const { return shld ? shld->scale.x : -1.0f; }
	float dotWidth() const { return dot ? dot->scale.x : -1.0f; }
};

}  // namespace ui

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace effects = spdn::effects;
namespace items = spdn::items;
namespace melee = items::weapon::melee;
namespace mobs = actors::mobs;
namespace sprites = actors::sprites;
namespace ui = spdn::ui;

using actors::Char;
using actors::Wave48TestChar;
using effects::FloatingText;

const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kHarvestBleedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sickle$HarvestBleedTracker";
const char* const kKineticTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$KineticTracker";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";

// ---------------------------------------------------------------------------
// 1. Sickle$HarvestBleedTracker (defined in Sickle.cpp, so reached through
//    the registry exactly like a save file reaches it).
// ---------------------------------------------------------------------------
void testHarvestBleedTracker() {
	check(spd::findClass(kHarvestBleedTracker) != nullptr,
	      "HarvestBleedTracker is registered");
	spd::Bundlable* const raw = spd::newInstance(kHarvestBleedTracker);
	check(raw != nullptr,
	      "HarvestBleedTracker constructs through the registry");
	if (raw == nullptr) {
		return;
	}
	check(std::strcmp(raw->javaClassName(), kHarvestBleedTracker) == 0,
	      "HarvestBleedTracker's name is the registry key");

	const spd::Ref<buffs::Buff> tracker(static_cast<buffs::Buff*>(raw));
	check(tracker->isInstanceOf(kFlavourBuff),
	      "HarvestBleedTracker is a FlavourBuff");
	check(tracker->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "HarvestBleedTracker is a Buff");

	// Save round-trip: store, restore through the registry, same class.
	spd::Bundle saved;
	saved.putBundlable("b", tracker.get());
	spd::Bundlable* const back = saved.get("b");
	check(back != nullptr, "HarvestBleedTracker restores from a save");
	if (back != nullptr) {
		check(std::strcmp(back->javaClassName(), kHarvestBleedTracker) == 0,
		      "the restored tracker is the same class");
		delete back;
	}

	// Effect: FlavourBuff's act() detaches and reports true.
	const spd::Ref<Wave48TestChar> ch = spd::makeRef<Wave48TestChar>();
	check(tracker->attachTo(*ch), "HarvestBleedTracker attaches");
	check(ch->buff(kHarvestBleedTracker) != nullptr,
	      "the attached tracker is in the char's buff set");
	check(tracker->act(), "HarvestBleedTracker::act returns true");
	check(ch->buff(kHarvestBleedTracker) == nullptr,
	      "HarvestBleedTracker::act detaches");
}

// ---------------------------------------------------------------------------
// 2. Kinetic's nested trackers.
// ---------------------------------------------------------------------------
void testKineticTrackers() {
	// KineticTracker: VFX priority and the one-shot act().
	const spd::Ref<items::weapon::enchantments::Kinetic::KineticTracker>
		tracker = spd::makeRef<
			items::weapon::enchantments::Kinetic::KineticTracker>();
	checkInt(tracker->actPriority(), actors::Actor::VFX_PRIO,
	         "KineticTracker runs at VFX priority");
	check(std::strcmp(tracker->javaClassName(), kKineticTracker) == 0,
	      "KineticTracker's name is the JVM binary name");

	const spd::Ref<Wave48TestChar> ch = spd::makeRef<Wave48TestChar>();
	check(tracker->attachTo(*ch), "KineticTracker attaches");
	checkInt(tracker->conservedDamage, 0,
	         "a fresh KineticTracker conserves nothing");
	tracker->conservedDamage = 7;
	check(tracker->act(), "KineticTracker::act returns true");
	check(ch->buff(kKineticTracker) == nullptr,
	      "KineticTracker::act detaches");

	// The tracker has no save fields of its own (Java overrides neither
	// storeInBundle nor restoreFromBundle), so its conserved damage does NOT
	// survive a save -- only the class identity does.
	spd::Bundle parent;
	parent.putBundlable("b", tracker.get());
	spd::Bundlable* const rawTracker = parent.get("b");
	check(rawTracker != nullptr, "KineticTracker round-trips");
	if (rawTracker != nullptr) {
		const spd::Ref<items::weapon::enchantments::Kinetic::KineticTracker>
			back(static_cast<
			     items::weapon::enchantments::Kinetic::KineticTracker*>(
				rawTracker));
		check(std::strcmp(back->javaClassName(), kKineticTracker) == 0,
		      "the restored tracker is the same class");
		checkInt(back->conservedDamage, 0,
		         "KineticTracker saves no conserved damage (Java has no "
		         "store override)");
	}

	// ConservedDamage: the PRESERVED_DAMAGE key round-trips and
	// damageBonus() is the ceil.
	const spd::Ref<items::weapon::enchantments::Kinetic::ConservedDamage>
		conserved = spd::makeRef<
			items::weapon::enchantments::Kinetic::ConservedDamage>();
	spd::Bundle seed;
	conserved->storeInBundle(seed);
	check(seed.contains(
	          items::weapon::enchantments::Kinetic::ConservedDamage::
	              PRESERVED_DAMAGE),
	      "ConservedDamage saves under Java's preserve_damage key");
	seed.putFloat(
		items::weapon::enchantments::Kinetic::ConservedDamage::
			PRESERVED_DAMAGE,
		4.2f);
	conserved->restoreFromBundle(seed);
	checkInt(conserved->damageBonus(), 5,
	         "damageBonus is ceil(preservedDamage)");

	spd::Bundle saved;
	saved.putBundlable("b", conserved.get());
	spd::Bundlable* const rawConserved = saved.get("b");
	check(rawConserved != nullptr, "ConservedDamage round-trips");
	if (rawConserved != nullptr) {
		const spd::Ref<items::weapon::enchantments::Kinetic::ConservedDamage>
			back(static_cast<items::weapon::enchantments::Kinetic::
			          ConservedDamage*>(rawConserved));
		checkInt(back->damageBonus(), 5,
		         "the preserved damage round-trips");
		check(std::strcmp(back->javaClassName(), kConservedDamage) == 0,
		      "the restored conserved damage is the same class");
	}
}

// ---------------------------------------------------------------------------
// 3. FloatingText's Statue weapon source.
// ---------------------------------------------------------------------------
void testFloatingTextStatueWeapon() {
	const spd::Ref<mobs::Statue> statue = spd::makeRef<mobs::Statue>();
	const spd::Ref<melee::Wave48TestWeapon> weapon =
		spd::makeRef<melee::Wave48TestWeapon>();
	statue->weapon_ = weapon;

	const spd::Ref<Wave48TestChar> defender = spd::makeRef<Wave48TestChar>();
	defender->HP = defender->HT = 100;
	defender->pos = 1;

	// A Statue's own weapon supplies the accuracy boost: the Java
	// `attacker instanceof Statue` branch.
	weapon->accuracy = 1.5f;
	checkInt(FloatingText::getHitReasonIcon(*statue, 1.0f, *defender, 2.0f),
	         FloatingText::HIT_WEP,
	         "a Statue's weapon accuracy is the hit reason");

	weapon->accuracy = 0.5f;
	checkInt(FloatingText::getMissReasonIcon(*statue, 1.0f, *defender, 1.0f),
	         FloatingText::MISS_WEP,
	         "a Statue's weapon accuracy is the miss reason");

	// A plain char owns no gear source: no weapon reason at all.
	const spd::Ref<Wave48TestChar> plain = spd::makeRef<Wave48TestChar>();
	checkInt(FloatingText::getHitReasonIcon(*plain, 1.0f, *defender, 2.0f),
	         -1, "a plain attacker has no weapon hit reason");
	checkInt(FloatingText::getMissReasonIcon(*plain, 1.0f, *defender, 1.0f),
	         -1, "a plain attacker has no weapon miss reason");
}

// ---------------------------------------------------------------------------
// 4. TargetHealthIndicator (the HealthBar fractions it drives).
// ---------------------------------------------------------------------------
void testTargetHealthIndicatorFractions() {
	const spd::Ref<ui::Wave48HealthProbe> indicator =
		spd::makeRef<ui::Wave48HealthProbe>();
	check(ui::TargetHealthIndicator::instance == indicator.get(),
	      "the indicator registers as the singleton");

	// 10 device pixels wide: the bar rounds each fraction UP to a pixel.
	indicator->setSize(10.0f, 2.0f);
	indicator->level(0.5f, 0.55f, 0.1f);
	checkNear(indicator->hpWidth(), 5.0f, "0.5 health is 5/10");
	checkNear(indicator->shieldWidth(), 6.0f, "0.55 shield rounds up to 6/10");
	checkNear(indicator->dotWidth(), 1.0f, "0.1 DOT rounds up to 1/10");

	indicator->level(0.333f, 0.0f, 0.0f);
	checkNear(indicator->hpWidth(), 4.0f, "0.333 health rounds up to 4/10");

	// The Char overload: health = HP/max, shield = (HP+shield)/max,
	// DOT/max, with max = max(HP + shield, HT).
	const spd::Ref<Wave48TestChar> ch = spd::makeRef<Wave48TestChar>();
	ch->HT = 100;
	ch->HP = 33;
	indicator->level(ch.get());
	checkNear(indicator->hpWidth(), 4.0f, "33/100 rounds up to 4/10");
	checkNear(indicator->shieldWidth(), 4.0f, "the no-shield bar is HP/HT");

	ch->HP = 120;
	indicator->level(ch.get());
	checkNear(indicator->hpWidth(), 10.0f,
	          "HP above HT divides by HP, not HT");
	checkNear(indicator->shieldWidth(), 10.0f,
	          "the shield bar shares the same denominator");

	// target() keeps live chars only.
	ch->HP = 50;
	indicator->target(ch.get());
	check(indicator->target() == ch.get(), "target stores a live char");
	ch->HP = 0;
	indicator->target(ch.get());
	check(indicator->target() == nullptr, "target clears a dead char");

	// update() follows a live target's sprite visibility.
	ch->HP = 50;
	const spd::Ref<sprites::CharSprite> sprite =
		spd::makeRef<sprites::CharSprite>();
	sprite->width = 16.0f;
	sprite->x = 7.0f;
	sprite->y = 9.0f;
	sprite->visible = true;
	ch->sprite = sprite.get();
	indicator->target(ch.get());
	indicator->update();
	check(indicator->visible, "a live visible target shows the indicator");
	checkNear(indicator->width(), 16.0f, "the indicator takes the sprite width");

	sprite->visible = false;
	indicator->update();
	check(!indicator->visible, "a hidden sprite hides the indicator");
	ch->sprite = nullptr;
}

// ---------------------------------------------------------------------------
// 5. Explosive's WARM/HOT pulse periods.
// ---------------------------------------------------------------------------
void testExplosivePulsePeriods() {
	items::weapon::curses::Explosive explosive;

	const spdn::sprites::ItemSprite::Glowing* glow = explosive.glowing();
	check(glow != nullptr, "a fresh Explosive has a glow");
	if (glow != nullptr) {
		checkInt(glow->color, 0x000000, "Explosive's glow is black");
		checkNear(glow->period, 1.0f,
		          "durability 100 pulses at the default 1.0 (BLACK)");
	}

	// durability is private; the save key is the public window onto it.
	spd::Bundle tracker;
	tracker.putInt("durability", 50);
	explosive.restoreFromBundle(tracker);
	glow = explosive.glowing();
	check(glow != nullptr, "durability 50 has a glow");
	if (glow != nullptr) {
		checkInt(glow->color, 0x000000, "WARM stays black");
		checkNear(glow->period, 0.5f, "durability 50 pulses at 0.5 (WARM)");
	}

	tracker = spd::Bundle();
	tracker.putInt("durability", 40);
	explosive.restoreFromBundle(tracker);
	checkNear(explosive.glowing()->period, 0.5f,
	          "durability 40 pulses at 0.5 (WARM)");

	tracker = spd::Bundle();
	tracker.putInt("durability", 10);
	explosive.restoreFromBundle(tracker);
	checkNear(explosive.glowing()->period, 0.25f,
	          "durability 10 pulses at 0.25 (HOT)");

	tracker = spd::Bundle();
	tracker.putInt("durability", 5);
	explosive.restoreFromBundle(tracker);
	checkNear(explosive.glowing()->period, 0.25f,
	          "durability 5 pulses at 0.25 (HOT)");

	tracker = spd::Bundle();
	tracker.putInt("durability", 51);
	explosive.restoreFromBundle(tracker);
	checkNear(explosive.glowing()->period, 1.0f,
	          "durability 51 pulses at 1.0 (BLACK)");

	// The tracker itself round-trips through the save key.
	spd::Bundle saved;
	explosive.storeInBundle(saved);
	checkInt(saved.getInt("durability"), 51, "durability saves");
	items::weapon::curses::Explosive restored;
	restored.restoreFromBundle(saved);
	checkNear(restored.glowing()->period, 1.0f,
	          "the restored tracker keeps the period");
}

}  // namespace

int main() {
	testHarvestBleedTracker();
	testKineticTrackers();
	testFloatingTextStatueWeapon();
	testTargetHealthIndicatorFractions();
	testExplosivePulsePeriods();

	if (g_failures == 0) {
		std::printf("test_wave48_weapon_tails: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave48_weapon_tails: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
