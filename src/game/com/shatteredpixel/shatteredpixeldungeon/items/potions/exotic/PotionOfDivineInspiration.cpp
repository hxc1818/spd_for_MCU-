// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfDivineInspiration (SPN v4.0.3), implementation.
// PotionOfDivineInspiration.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDivineInspiration";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDivineInspiration$DivineInspirationTracker";

// Java: private static final String BOOSTED_TIERS = "boosted_tiers"; (:157).
const char* const kBoostedTiers = "boosted_tiers";

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:55).
bool PotionOfDivineInspiration::identifiedByUse = false;

// Java (:50-53): the icon is an unported asset id; the data is real.
PotionOfDivineInspiration::PotionOfDivineInspiration() {
	talentFactor = 2.0f;
}

// Java (:58-146).
void PotionOfDivineInspiration::drink(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfDivineInspiration::drink: hero is null (Java NPE'd at "
			"hero.belongings, PotionOfDivineInspiration.java:63)");
	}

	if (!isKnown()) {
		// Java (:62-65).
		identify(true);
		curItem = detach(&hero->belongings.backpack);
		identifiedByUse = true;
	} else {
		// Java (:66-68).
		identifiedByUse = false;
	}

	// Java (:70-72): enabled[1..4] = true; the array is read only by the
	// unported window's enabled(index) override.
	const spd::Ref<actors::buffs::Buff> tracker = hero->buff(kTracker);
	if (tracker != nullptr) {
		bool allBoosted = true;
		for (int32_t i = 1; i <= 4; ++i) {
			if (static_cast<DivineInspirationTracker*>(tracker.get())
			        ->isBoosted(i)) {
				// Java (:82): enabled[i] = false;
			} else {
				allBoosted = false;
			}
		}

		if (allBoosted) {
			// Java (:88): GLog.w(Messages.get(this, "no_more_points")) -- UI
			// log only; the early return is real.
			return;
		}
	}

	// Java (:92-113): GameScene.show(new WndOptions(...)) -- WndOptions,
	// ItemSprite, GameScene and TalentsPane are unported. boostTier() is the
	// window's onSelect body.
	unportedMethod(
		"PotionOfDivineInspiration::drink",
		"WndOptions, ItemSprite, GameScene, TalentsPane and StatusPane");
}

// Java (:166-208).
void PotionOfDivineInspiration::boostTier(actors::hero::Hero& hero,
                                          int32_t tier) {
	if (tier < 1 || tier > 4) {
		// Java indexes enabled[index+1] for index 0..3.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"PotionOfDivineInspiration::boostTier: tier %d is outside 1..4",
			tier);
	}

	// Java (:169): Buff.affect(curUser, DivineInspirationTracker.class)
	//   .setBoosted(index+1);
	actors::buffs::Buff::affect<DivineInspirationTracker>(refOf(hero, "PotionOfDivineInspiration::boostTier"),
	                                                      kTracker)
		->setBoosted(tier);

	if (!identifiedByUse) {
		// Java (:171-173): curItem.detach(curUser.belongings.backpack);
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfDivineInspiration::boostTier: curItem is null (Java "
				"NPE'd at curItem.detach, PotionOfDivineInspiration.java:172)");
		}
		(void)curItem->detach(&hero.belongings.backpack);
	}
	identifiedByUse = false;

	// Java (:176-177).
	hero.busy();
	// Java (:177): curUser.sprite.operate(curUser.pos) -- VFX only.
	// Java (:179): curUser.spendAndNext(1f);
	hero.spendAndNext(1.0f);

	// Java (:181-188): the unspent-talents scan only sets StatusPane's blink
	// and WndHero's last index -- UI state, unported.
	// Java (:190-204): GameScene.showlevelUpStars(), Sample, Flare and GLog --
	// UI/audio/VFX only.

	if (!anonymous) {
		// Java (:206): Catalog.countUse( PotionOfDivineInspiration.class ) --
		// Catalog is unported (journal/statistics only).
		// Java (:207-209): if (Random.Float() < talentChance)
		// Talent.onPotionUsed(curUser, curUser.pos, talentFactor);
		if (spd::game::com::watabou::utils::Random::Float() < talentChance) {
			actors::hero::talent::onPotionUsed(hero, hero.pos, talentFactor);
		}
	}
}

// ---------------------------------------------------------------------------
// PotionOfDivineInspiration.DivineInspirationTracker (:148-157)
// ---------------------------------------------------------------------------

// Java's instance initializer (:150-153) and the boostedTiers field (:155).
PotionOfDivineInspiration::DivineInspirationTracker::DivineInspirationTracker()
	: boostedTiers(5, false) {
	type = buffType::POSITIVE;
	revivePersists = true;
}

// Java (:159-164).
void PotionOfDivineInspiration::DivineInspirationTracker::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	const std::unique_ptr<bool[]> raw(new bool[boostedTiers.size()]);
	for (size_t i = 0; i < boostedTiers.size(); ++i) {
		raw[i] = boostedTiers[i];
	}
	bundle.putBooleanArray(kBoostedTiers, raw.get(), boostedTiers.size());
}

// Java (:166-171).
void PotionOfDivineInspiration::DivineInspirationTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	boostedTiers = bundle.getBooleanArray(kBoostedTiers);
}

// Java (:173-175). Java indexes the array unchecked; the port reports the
// out-of-range index instead of reading out of bounds.
void PotionOfDivineInspiration::DivineInspirationTracker::setBoosted(
	int32_t tier) {
	if (tier < 0 || static_cast<size_t>(tier) >= boostedTiers.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"DivineInspirationTracker::setBoosted: tier %d, array length %d",
			tier, static_cast<int>(boostedTiers.size()));
	}
	boostedTiers[static_cast<size_t>(tier)] = true;
}

// Java (:177-179).
bool PotionOfDivineInspiration::DivineInspirationTracker::isBoosted(
	int32_t tier) const {
	if (tier < 0 || static_cast<size_t>(tier) >= boostedTiers.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"DivineInspirationTracker::isBoosted: tier %d, array length %d",
			tier, static_cast<int>(boostedTiers.size()));
	}
	return boostedTiers[static_cast<size_t>(tier)];
}

const char*
PotionOfDivineInspiration::DivineInspirationTracker::javaClassName() const {
	return kTracker;
}

bool PotionOfDivineInspiration::DivineInspirationTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
PotionOfDivineInspiration::DivineInspirationTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfDivineInspiration::javaClassName() const {
	return kName;
}

const messages::MessageClass*
PotionOfDivineInspiration::staticMessageClass() {
	static const messages::MessageClass kPotionOfDivineInspirationClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfDivineInspirationClass;
}

const messages::MessageClass* PotionOfDivineInspiration::messageClass() const {
	return staticMessageClass();
}

bool PotionOfDivineInspiration::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfDivineInspiration = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDivineInspiration",
	PotionOfDivineInspiration);
const bool kRegisteredDivineInspirationTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDivineInspiration$DivineInspirationTracker",
	PotionOfDivineInspiration::DivineInspirationTracker);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
