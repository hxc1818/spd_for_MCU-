// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth
// (SPN v4.0.3), implementation. RingOfWealth.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"

#include <cstring>
#include <memory>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/UnstableBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/UnstableSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/generated_stones.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth$Wealth";
const char* const kTriesName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfWealth$TriesToDropTracker";
const char* const kDropsName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfWealth$DropsToEquipTracker";

const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kExoticPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kExoticScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";

// Java (:109-110): private static final String TRIES_TO_DROP = "tries_to_drop";
// DROPS_TO_RARE = "drops_to_rare";
const char* const kTriesToDrop = "tries_to_drop";
const char* const kDropsToRare = "drops_to_rare";

// Java (:187): private static int latestDropTier = 0; -- private to this file.
int32_t& latestDropTier() {
	static int32_t tier = 0;
	return tier;
}

namespace wu = com::watabou::utils;

// Java's superclass chain of a nested RingBuff:
//   Wealth -> Ring$RingBuff -> Buff -> Actor -> Object
// A RingBuff is an INNER class of Ring, not a Ring subclass, so Ring itself is
// not in this chain.
const messages::MessageClass* ringBuffParentChain() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
		&kActorClass};
	static const messages::MessageClass kRingBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff",
		&kBuffClass};
	return &kRingBuffClass;
}

// Buff.affect(target, Class) needs a Ref<Char>; this port's target is a
// borrowed Char& (the caller owns it), so the same two steps are performed
// directly: reuse the attached buff, else construct + attachTo. `created`
// reports Java's `buff == null` test before the call, which tryForBonusDrop
// needs to seed a fresh counter.
template <class T>
spd::Ref<T> affectBuff(actors::Char& target, const char* buffName,
                       bool* created) {
	spd::Ref<T> buff = std::static_pointer_cast<T>(target.buff(buffName));
	if (buff == nullptr) {
		buff = spd::makeRef<T>();
		buff->attachTo(target);
		*created = true;
	} else {
		*created = false;
	}
	return buff;
}

// Java: Reflection.newInstance(name) over the port's class registry. A name
// with no C++ port aborts inside the registry's unportedClass() stub; a name
// missing from the registry entirely refuses here.
spd::Ref<Item> newItem(const char* javaName) {
	spd::Bundlable* const raw = spd::newInstance(javaName);
	if (raw == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"RingOfWealth: no C++ port is registered for %s", javaName);
	}
	return spd::Ref<Item>(static_cast<Item*>(raw));
}

// The generic cast Java's return types gave for free. The registry's category
// tables are data, so a wrong entry must fail loudly, not as UB.
template <class T>
spd::Ref<T> castItem(const spd::Ref<Item>& item, const char* javaName,
                     const char* method) {
	if (item == nullptr || !item->isInstanceOf(javaName)) {
		spd::throwJavaException(
			"ClassCastException", "%s: expected a %s, got %s", method,
			javaName, item == nullptr ? "null" : item->javaClassName());
	}
	return std::static_pointer_cast<T>(item);
}

// Java (:227-239): the low-value consumable.
spd::Ref<Item> genLowValueConsumable() {
	switch (wu::Random::Int(4)) {
		case 0:
		default: {
			// Java: Item i = new Gold().random();
			//       return i.quantity(i.quantity()/2);
			const spd::Ref<Item> i = spd::makeRef<Gold>();
			i->random();
			i->quantity(i->quantity() / 2);
			return i;
		}
		case 1:
			return Generator::randomUsingDefaults(Generator::Category::STONE);
		case 2:
			return Generator::randomUsingDefaults(Generator::Category::POTION);
		case 3:
			return Generator::randomUsingDefaults(Generator::Category::SCROLL);
	}
}

// Java (:241-267): the mid-value consumable.
spd::Ref<Item> genMidValueConsumable() {
	switch (wu::Random::Int(6)) {
		case 0:
		default: {
			const spd::Ref<Item> i = genLowValueConsumable();
			i->quantity(i->quantity() * 2);
			return i;
		}
		case 1: {
			const spd::Ref<Item> i =
				Generator::randomUsingDefaults(Generator::Category::POTION);
			if (!i->isInstanceOf(kExoticPotionName)) {
				// Java: Reflection.newInstance(ExoticPotion.regToExo.get(
				//     i.getClass())). A missing mapping is Java's null Class
				// fed to newInstance (an NPE); refuse loudly instead.
				const std::string* const exo =
					potions::exotic::ExoticPotion::regToExo().find(
						std::string(i->javaClassName()));
				if (exo == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"RingOfWealth::genMidValueConsumable: "
						"ExoticPotion.regToExo has no entry for %s",
						i->javaClassName());
				}
				return newItem(exo->c_str());
			}
			return newItem(i->javaClassName());
		}
		case 2: {
			const spd::Ref<Item> i =
				Generator::randomUsingDefaults(Generator::Category::SCROLL);
			if (!i->isInstanceOf(kExoticScrollName)) {
				const char* const exo =
					scrolls::exotic::ExoticScroll::exoticFor(
						i->javaClassName());
				if (exo == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"RingOfWealth::genMidValueConsumable: "
						"ExoticScroll.regToExo has no entry for %s",
						i->javaClassName());
				}
				return newItem(exo);
			}
			return newItem(i->javaClassName());
		}
		case 3:
			if (wu::Random::Int(2) == 0) {
				return spd::makeRef<potions::brews::UnstableBrew>();
			}
			return spd::makeRef<spells::UnstableSpell>();
		case 4:
			return spd::makeRef<bombs::Bomb>();
		case 5:
			return spd::makeRef<Honeypot>();
	}
}

// Java (:269-285): the high-value consumable.
spd::Ref<Item> genHighValueConsumable() {
	switch (wu::Random::Int(4)) {
		case 0:
		default: {
			const spd::Ref<Item> i = genMidValueConsumable();
			if (i->isInstanceOf(kBombName)) {
				return spd::makeRef<bombs::Bomb::DoubleBomb>();
			}
			i->quantity(i->quantity() * 2);
			return i;
		}
		case 1:
			return spd::makeRef<stones::StoneOfEnchantment>();
		case 2:
			if (wu::Random::Float() <
			    trinkets::ExoticCrystals::consumableExoticChance()) {
				return spd::makeRef<potions::exotic::PotionOfDivineInspiration>();
			}
			return spd::makeRef<potions::PotionOfExperience>();
		case 3:
			if (wu::Random::Float() <
			    trinkets::ExoticCrystals::consumableExoticChance()) {
				return spd::makeRef<scrolls::exotic::ScrollOfMetamorphosis>();
			}
			return spd::makeRef<scrolls::ScrollOfTransmutation>();
	}
}

// Java (:287-326): the equipment drop.
spd::Ref<Item> genEquipmentDrop(int32_t level) {
	spd::Ref<Item> result;
	// each upgrade increases depth used for calculating drops by 1
	const int32_t floorset = (Dungeon::depth + level) / 5;
	switch (wu::Random::Int(5)) {
		default:
		case 0:
		case 1: {
			const spd::Ref<Item> wi =
				Generator::randomWeapon(floorset, true);
			weapon::Weapon& w =
				*castItem<weapon::Weapon>(
					wi, kWeaponName, "RingOfWealth::genEquipmentDrop");
			if (!w.hasGoodEnchant() && wu::Random::Int(10) < level) {
				w.enchant();
			} else if (w.hasCurseEnchant()) {
				w.enchant(spd::Ref<weapon::Weapon::Enchantment>());
			}
			result = wi;
			break;
		}
		case 2: {
			const spd::Ref<Item> ai = Generator::randomArmor(floorset);
			armor::Armor& a =
				*castItem<armor::Armor>(
					ai, kArmorName, "RingOfWealth::genEquipmentDrop");
			if (!a.hasGoodGlyph() && wu::Random::Int(10) < level) {
				a.inscribe();
			} else if (a.hasCurseGlyph()) {
				a.inscribe(spd::Ref<armor::Armor::Glyph>());
			}
			result = ai;
			break;
		}
		case 3:
			result =
				Generator::randomUsingDefaults(Generator::Category::RING);
			break;
		case 4:
			result = Generator::random(Generator::Category::ARTIFACT);
			break;
	}
	// minimum level is 1/2/3/4/5/6 when ring level is 1/3/5/7/9/11
	if (result->isUpgradable()) {
		const int32_t minLevel = (level + 1) / 2;
		if (result->level() < minLevel) {
			result->level(minLevel);
		}
	}
	result->cursed = false;
	result->cursedKnown = true;
	if (result->level() >= 2) {
		latestDropTier() = 4;
	} else {
		latestDropTier() = 3;
	}
	return result;
}

}  // namespace

// Java (:210-225): the consumable roll. Public so Lucky.genLoot() can call it
// (the tables below stay file-local).
spd::Ref<Item> RingOfWealth::genConsumableDrop(int32_t level) {
	const float roll = wu::Random::Float();
	// 60% chance - 4% per level. Starting from +15: 0%
	if (roll < (0.6f - 0.04f * static_cast<float>(level))) {
		latestDropTier() = 1;
		return genLowValueConsumable();
	}
	// 30% chance + 2% per level. Starting from +15: 60%-2%*(lvl-15)
	else if (roll < (0.9f - 0.02f * static_cast<float>(level))) {
		latestDropTier() = 2;
		return genMidValueConsumable();
	}
	// 10% chance + 2% per level. Starting from +15: 40%+2%*(lvl-15)
	else {
		latestDropTier() = 3;
		return genHighValueConsumable();
	}
}

// Java (:58-61): the instance initializer. icon is an unported asset id (see
// the header), so only the buffClass assignment is representable.
RingOfWealth::RingOfWealth() {
	icon = sprites::ItemSpriteSheet::Icons::RING_WEALTH;
	buffClassName = kBuffName;
}

// Java (:66-68): (float)Math.pow(LOOT_FACTOR, bonus).
float RingOfWealth::dropChanceMultiplier(int32_t bonus) {
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(LOOT_FACTOR), static_cast<double>(bonus)));
}

// Java (:70-72): the Char overload reads the BUFFED bonus of Wealth.
float RingOfWealth::dropChanceMultiplier(actors::Char& target) {
	return dropChanceMultiplier(Ring::getBuffedBonus(target, kBuffName));
}

// Java (:74-77).
spd::Ref<Ring::RingBuff> RingOfWealth::buff() {
	return spd::makeRef<Wealth>();
}

// Java (:81-96).
spd::String RingOfWealth::statsInfo() {
	if (isIdentified()) {
		spd::String info = messages::Messages::get(
			messageClass(), "stats",
			messages::Messages::decimalFormat(
				"#.##",
				100.0f * (dropChanceMultiplier(soloBuffedBonus()) - 1.0f)));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   messages::Messages::decimalFormat(
						   "#.##",
						   100.0f *
							   (dropChanceMultiplier(
									combinedBuffedBonus(*Dungeon::hero)) -
								1.0f)));
		}

		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats",
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (dropChanceMultiplier(1) - 1.0f)));
	}
}

// Java (:98-102). A cursed ring lowers the shown level by 3 (floor -1).
spd::String RingOfWealth::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return messages::Messages::decimalFormat(
	           "#.##", 100.0f * (dropChanceMultiplier(level + 1) - 1.0f)) +
	       spd::String("%");
}

// Java (:128-182).
spd::ArrayList<spd::Ref<Item>> RingOfWealth::tryForBonusDrop(
	actors::Char& target, int32_t tries) {
	const int32_t bonus = Ring::getBuffedBonus(target, kBuffName);

	// Java: if (bonus <= 0) return null; -- an empty list is the port's null
	// (both callers test null || isEmpty, see the header).
	if (bonus <= 0) {
		return spd::ArrayList<spd::Ref<Item>>();
	}

	bool freshTries = false;
	spd::Ref<TriesToDropTracker> triesToDrop =
		affectBuff<TriesToDropTracker>(target, kTriesName, &freshTries);
	if (freshTries) {
		triesToDrop->countUp(
			static_cast<float>(wu::Random::NormalIntRange(0, 20)));
	}

	bool freshDrops = false;
	spd::Ref<DropsToEquipTracker> dropsToEquip =
		affectBuff<DropsToEquipTracker>(target, kDropsName, &freshDrops);
	if (freshDrops) {
		dropsToEquip->countUp(
			static_cast<float>(wu::Random::NormalIntRange(5, 10)));
	}

	// now handle reward logic
	spd::ArrayList<spd::Ref<Item>> drops;

	triesToDrop->countDown(static_cast<float>(tries));
	while (triesToDrop->count() <= 0.0f) {
		if (dropsToEquip->count() <= 0.0f) {
			int32_t equipBonus = 0;

			// A second ring of wealth can be at most +1 when calculating
			// wealth bonus for equips. The iteration order is the port's
			// insertion-ordered buff set; Java's HashSet order is hash-based
			// and not reproducible (a documented data-format hazard, see
			// Random::chances).
			for (const spd::Ref<actors::buffs::Buff>& b :
			     target.buffs(kBuffName)) {
				Wealth* const w = static_cast<Wealth*>(b.get());
				if (w->buffedLvl() > equipBonus) {
					equipBonus =
						w->buffedLvl() + spd::Math::min(equipBonus, 2);
				} else {
					equipBonus += spd::Math::min(w->buffedLvl(), 2);
				}
			}

			spd::Ref<Item> i;
			do {
				i = genEquipmentDrop(equipBonus - 1);
				// Java: Challenges.isItemBlocked(i) -- the port's reduced API
				// takes only `item instanceof Dewdrop`, and genEquipmentDrop
				// never produces a Dewdrop, so the answer is exactly false.
			} while (Challenges::isItemBlocked(false));
			drops.add(i);
			dropsToEquip->countUp(
				static_cast<float>(wu::Random::NormalIntRange(5, 10)));
		} else {
			spd::Ref<Item> i;
			do {
				i = genConsumableDrop(bonus - 1);
				// See above: never a Dewdrop.
			} while (Challenges::isItemBlocked(false));
			drops.add(i);
			dropsToEquip->countDown(1.0f);
		}
		triesToDrop->countUp(
			static_cast<float>(wu::Random::NormalIntRange(0, 20)));
	}

	return drops;
}

// Java (:112-124).
void RingOfWealth::storeInBundle(spd::Bundle& bundle) const {
	Ring::storeInBundle(bundle);
	bundle.putFloat(kTriesToDrop, triesToDrop);
	bundle.putInt(kDropsToRare, dropsToRare);
}

void RingOfWealth::restoreFromBundle(spd::Bundle& bundle) {
	Ring::restoreFromBundle(bundle);
	triesToDrop = bundle.getFloat(kTriesToDrop);
	dropsToRare = bundle.getInt(kDropsToRare);
}

// Java (:189-208).
void RingOfWealth::showFlareForBonusDrop(watabou::noosa::Visual* vis) {
	if (vis == nullptr || vis->parent == nullptr) {
		return;
	}
	switch (latestDropTier()) {
		default:
			break;  // do nothing
		case 1:
			spd::makeRef<effects::Flare>(6, 20.0f)
				->color(0x00FF00, true)
				.show(*vis->parent, *vis, 3.0f);
			break;
		case 2:
			spd::makeRef<effects::Flare>(6, 24.0f)
				->color(0x00AAFF, true)
				.show(*vis->parent, *vis, 3.33f);
			break;
		case 3:
			spd::makeRef<effects::Flare>(6, 28.0f)
				->color(0xAA00FF, true)
				.show(*vis->parent, *vis, 3.67f);
			break;
		case 4:
			spd::makeRef<effects::Flare>(6, 32.0f)
				->color(0xFFAA00, true)
				.show(*vis->parent, *vis, 4.0f);
			break;
	}
	latestDropTier() = 0;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfWealth::Wealth::javaClassName() const {
	return kBuffName;
}

const messages::MessageClass* RingOfWealth::Wealth::staticMessageClass() {
	static const messages::MessageClass kChain{kBuffName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfWealth::Wealth::messageClass() const {
	return staticMessageClass();
}

bool RingOfWealth::Wealth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

// Java (:328-332): { revivePersists = true; }
RingOfWealth::TriesToDropTracker::TriesToDropTracker() {
	revivePersists = true;
}

const char* RingOfWealth::TriesToDropTracker::javaClassName() const {
	return kTriesName;
}

const messages::MessageClass*
RingOfWealth::TriesToDropTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTriesName, actors::buffs::CounterBuff::messageClass()};
	return &kChain;
}

bool RingOfWealth::TriesToDropTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTriesName) == 0 ||
	       actors::buffs::CounterBuff::isInstanceOf(javaClassName);
}

// Java (:334-338): { revivePersists = true; }
RingOfWealth::DropsToEquipTracker::DropsToEquipTracker() {
	revivePersists = true;
}

const char* RingOfWealth::DropsToEquipTracker::javaClassName() const {
	return kDropsName;
}

const messages::MessageClass*
RingOfWealth::DropsToEquipTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDropsName, actors::buffs::CounterBuff::messageClass()};
	return &kChain;
}

bool RingOfWealth::DropsToEquipTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kDropsName) == 0 ||
	       actors::buffs::CounterBuff::isInstanceOf(javaClassName);
}

const char* RingOfWealth::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfWealth::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfWealth::messageClass() const {
	return staticMessageClass();
}

bool RingOfWealth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfWealth = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth",
	RingOfWealth);
const bool kRegisteredRingOfWealthWealth = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth$Wealth",
	RingOfWealth::Wealth);
const bool kRegisteredRingOfWealthTries = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfWealth$TriesToDropTracker",
	RingOfWealth::TriesToDropTracker);
const bool kRegisteredRingOfWealthDrops = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfWealth$DropsToEquipTracker",
	RingOfWealth::DropsToEquipTracker);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfWealth> (*volatile const kLinkRingOfWealth)() = []() {
	return spd::Ref<RingOfWealth>(new RingOfWealth());
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
