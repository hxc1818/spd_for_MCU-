// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. RecallInscription (SPN v4.0.3), implementation. RecallInscription.h
// owns the port's scope, its representation decisions and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/RecallInscription.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"RecallInscription";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"RecallInscription$UsedItemTracker";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kExoticScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ExoticScroll";
const char* const kRunestone =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kInventoryStone =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone";
const char* const kScrollOfTransmutation =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfTransmutation";
const char* const kScrollOfMetamorphosis =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfMetamorphosis";
const char* const kScrollOfEnchantment =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfEnchantment";
const char* const kStoneOfAugmentation =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfAugmentation";
const char* const kStoneOfEnchantment =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfEnchantment";

// Java: HeroIcon.RECALL_GLYPH (:54). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_RECALL_GLYPH = 45;
// Java: BuffIndicator.GLYPH_RECALL (:147). The UI layer is unported; the id
// is Java's verbatim.
constexpr int32_t BUFF_INDICATOR_GLYPH_RECALL = 78;

RecallInscription& recallInscriptionInstance() {
	static RecallInscription instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Java: Reflection.newInstance(Class<? extends Item>): the registry entry is
// the class, the result is an Item. Java returned null for an unknown class
// and the caller NPE'd; the port refuses with the class's name.
spd::Ref<items::Item> newItem(const spd::Class* cls, const char* where) {
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: item class is null (Java NPE'd in Reflection.newInstance)",
			where);
	}
	spd::Bundlable* const raw = spd::newInstance(cls->name);
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under the Java name \"%s\"",
			where, cls->name);
	}
	// Java's generic (Item) cast: the registry entry names an Item subclass.
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

}  // namespace

RecallInscription& RecallInscription::INSTANCE = recallInscriptionInstance();

// ---------------------------------------------------------------------------
// RecallInscription$UsedItemTracker (:137-174).
// ---------------------------------------------------------------------------

// Java's instance initializer (:139-141).
RecallInscription::UsedItemTracker::UsedItemTracker() {
	type = buffType::POSITIVE;
}

// Java (:145-148).
int32_t RecallInscription::UsedItemTracker::icon() {
	return BUFF_INDICATOR_GLYPH_RECALL;
}

// Java (:150-154).
float RecallInscription::UsedItemTracker::iconFadePercent() {
	Hero& hero = requireHero("RecallInscription$UsedItemTracker::iconFadePercent");
	const float duration =
		hero.pointsInTalent(Talent::RECALL_INSCRIPTION) == 2 ? 300.0f : 10.0f;
	return spd::Math::max(0.0f,
	                      (duration - visualcooldown()) / duration);
}

// Java (:156-159).
spd::String RecallInscription::UsedItemTracker::desc() {
	const spd::Ref<items::Item> used =
		newItem(item, "RecallInscription$UsedItemTracker::desc");
	return messages::Messages::get(messageClass(), "desc",
	                               messages::Messages::titleCase(
		                               used->name()),
	                               dispTurns());
}

// Java (:163-173).
void RecallInscription::UsedItemTracker::storeInBundle(
	spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putClass("item", item);
}

void RecallInscription::UsedItemTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	item = bundle.getClass("item");
}

const char* RecallInscription::UsedItemTracker::javaClassName() const {
	return kTrackerName;
}

bool RecallInscription::UsedItemTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
RecallInscription::UsedItemTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:48-176).
// ---------------------------------------------------------------------------

// Java (:52-55).
int32_t RecallInscription::icon() {
	return HERO_ICON_RECALL_GLYPH;
}

// Java (:57-60).
spd::String RecallInscription::desc() {
	Hero& hero = requireHero("RecallInscription::desc");
	return messages::Messages::get(
		       messageClass(), "desc",
		       hero.pointsInTalent(Talent::RECALL_INSCRIPTION) == 2 ? 300
		                                                          : 10) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:62-101).
void RecallInscription::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	const spd::Ref<buffs::Buff> trackerRef =
		hero.buff(kTrackerName);
	if (trackerRef == nullptr) {
		return;
	}
	const spd::Ref<UsedItemTracker> tracker =
		std::static_pointer_cast<UsedItemTracker>(trackerRef);

	const spd::Ref<items::Item> item =
		newItem(tracker->item, "RecallInscription::onCast");

	item->setCurrent(&hero);

	// hero.sprite.operate(hero.pos) -- the sprite layer.
	// Enchanting.show(hero, item) -- VFX.

	if (item->isInstanceOf(kScroll)) {
		const spd::Ref<items::scrolls::Scroll> scroll =
			std::static_pointer_cast<items::scrolls::Scroll>(item);
		scroll->anonymize();
		scroll->talentChance = 0.0f;  // does not trigger on-scroll effects
		scroll->doRead();
	} else if (item->isInstanceOf(kRunestone)) {
		const spd::Ref<items::stones::Runestone> stone =
			std::static_pointer_cast<items::stones::Runestone>(item);
		stone->anonymize();
		if (item->isInstanceOf(kInventoryStone)) {
			std::static_pointer_cast<items::stones::InventoryStone>(item)
				->directActivate();
		} else {
			// Java defers this with ShatteredPixelDungeon.runOnRenderThread
			// because a time-freeze cancel could stop stone throwing from
			// working. The port is single-threaded, so the throw runs
			// directly at the same point of the flow.
			item->doThrow(&hero);
		}
	}

	onSpellCast(tome, hero);
	if (hero.buff(kTrackerName) != nullptr) {
		hero.buff(kTrackerName)->detach();
	}
}

// Java (:103-128).
float RecallInscription::chargeUse(Hero& hero) {
	const spd::Ref<buffs::Buff> trackerRef =
		hero.buff(kTrackerName);
	if (trackerRef == nullptr) {
		return 0.0f;
	}
	const spd::Class* const itemClass =
		std::static_pointer_cast<UsedItemTracker>(trackerRef)->item;
	if (itemClass == nullptr) {
		return 0.0f;
	}

	// Java asks Class.isAssignableFrom; the port asks the constructed
	// instance's isInstanceOf chain (see the header).
	const spd::Ref<items::Item> item =
		newItem(itemClass, "RecallInscription::chargeUse");

	if (item->isInstanceOf(kExoticScroll)) {
		if (std::strcmp(itemClass->name, kScrollOfMetamorphosis) == 0 ||
		    std::strcmp(itemClass->name, kScrollOfEnchantment) == 0) {
			return 8.0f;
		}
		return 4.0f;
	} else if (item->isInstanceOf(kScroll)) {
		if (std::strcmp(itemClass->name, kScrollOfTransmutation) == 0) {
			return 6.0f;
		}
		return 3.0f;
	} else if (item->isInstanceOf(kRunestone)) {
		if (std::strcmp(itemClass->name, kStoneOfAugmentation) == 0 ||
		    std::strcmp(itemClass->name, kStoneOfEnchantment) == 0) {
			return 4.0f;
		}
		return 2.0f;
	}
	return 0.0f;
}

// Java (:130-135).
bool RecallInscription::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::RECALL_INSCRIPTION) &&
	       hero.buff(kTrackerName) != nullptr;
}

const messages::MessageClass* RecallInscription::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredUsedItemTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"RecallInscription$UsedItemTracker",
	RecallInscription::UsedItemTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
