// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring
// (SPN v4.0.3), implementation. Ring.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <set>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfAccuracy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfArcana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfElements.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEvasion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfFuror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfSharpshooting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfTenacity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

// Static-archive linkage anchors defined by the twelve hand-ported ring
// translation units (one per ring). Ring::Ring() references each of them, so
// the linker cannot drop a ring's object file -- and with it that ring's
// SPD_REGISTER_CLASS initialisers -- from the static library. Each anchor is a
// never-called thunk whose lambda constructs the ring, so the ring's
// constructor (and vtable) is named in the same TU.
extern spd::Ref<RingOfAccuracy> (*volatile const kLinkRingOfAccuracy)();
extern spd::Ref<RingOfArcana> (*volatile const kLinkRingOfArcana)();
extern spd::Ref<RingOfElements> (*volatile const kLinkRingOfElements)();
extern spd::Ref<RingOfEnergy> (*volatile const kLinkRingOfEnergy)();
extern spd::Ref<RingOfEvasion> (*volatile const kLinkRingOfEvasion)();
extern spd::Ref<RingOfForce> (*volatile const kLinkRingOfForce)();
extern spd::Ref<RingOfFuror> (*volatile const kLinkRingOfFuror)();
extern spd::Ref<RingOfHaste> (*volatile const kLinkRingOfHaste)();
extern spd::Ref<RingOfMight> (*volatile const kLinkRingOfMight)();
extern spd::Ref<RingOfSharpshooting> (*volatile const kLinkRingOfSharpshooting)();
extern spd::Ref<RingOfTenacity> (*volatile const kLinkRingOfTenacity)();
extern spd::Ref<RingOfWealth> (*volatile const kLinkRingOfWealth)();

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kRingBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kEnhancedRingsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.EnhancedRings";
const char* const kSpiritFormBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff";

// Java (:315): private static final String LEVELS_TO_ID = "levels_to_ID";
const char* const kLevelsToID = "levels_to_ID";

// Java's unchecked `target.buff(SpiritForm.SpiritFormBuff.class)` casts in
// getBonus()/getBuffedBonus(), validated through the buff's own isInstanceOf
// chain (-fno-rtti).
actors::hero::spells::SpiritForm::SpiritFormBuff& asSpiritForm(
	const spd::Ref<actors::buffs::Buff>& raw) {
	if (!raw->isInstanceOf(kSpiritFormBuffName)) {
		spd::throwJavaException(
			"ClassCastException",
			"Ring: %s cannot be cast to SpiritForm$SpiritFormBuff",
			raw->javaClassName());
	}
	return static_cast<actors::hero::spells::SpiritForm::SpiritFormBuff&>(
		*raw);
}

// Java (:55-70): the gem labels, in the Java LinkedHashMap's order. The
// sprite ids are unported, so the handler's image map maps every label to 0.
const char* const kGems[] = {
	"garnet",  "ruby",    "topaz",  "emerald", "onyx",   "opal",
	"tourmaline", "sapphire", "amethyst", "quartz", "agate", "diamond",
};

// Java: private static ItemStatusHandler<Ring> handler; (:72).
std::unique_ptr<ItemStatusHandler<Ring>>& handlerSlot() {
	static std::unique_ptr<ItemStatusHandler<Ring>> handler;
	return handler;
}

// Pre-handler fallback (see Ring.h): ItemStatusHandler.known, keyed by JVM
// binary name. Used until initGems()/restore() installs the global handler.
std::set<std::string>& knownClasses() {
	static std::set<std::string> known;
	return known;
}

// The handler's class list is Generator.Category.RING.classes, in order.
spd::ArrayList<spd::String> ringClasses() {
	spd::ArrayList<spd::String> classes;
	for (const char* const name : Generator::info(Generator::Category::RING).classes) {
		classes.add(spd::String(name));
	}
	return classes;
}

// The handler's label -> sprite image map, in Java's insertion order (:55-70).
spd::HashMap<ItemStatusKey, int32_t> gemImages() {
	spd::HashMap<ItemStatusKey, int32_t> images;
	images.put(std::string("garnet"), sprites::ItemSpriteSheet::RING_GARNET);
	images.put(std::string("ruby"), sprites::ItemSpriteSheet::RING_RUBY);
	images.put(std::string("topaz"), sprites::ItemSpriteSheet::RING_TOPAZ);
	images.put(std::string("emerald"), sprites::ItemSpriteSheet::RING_EMERALD);
	images.put(std::string("onyx"), sprites::ItemSpriteSheet::RING_ONYX);
	images.put(std::string("opal"), sprites::ItemSpriteSheet::RING_OPAL);
	images.put(std::string("tourmaline"), sprites::ItemSpriteSheet::RING_TOURMALINE);
	images.put(std::string("sapphire"), sprites::ItemSpriteSheet::RING_SAPPHIRE);
	images.put(std::string("amethyst"), sprites::ItemSpriteSheet::RING_AMETHYST);
	images.put(std::string("quartz"), sprites::ItemSpriteSheet::RING_QUARTZ);
	images.put(std::string("agate"), sprites::ItemSpriteSheet::RING_AGATE);
	images.put(std::string("diamond"), sprites::ItemSpriteSheet::RING_DIAMOND);
	return images;
}

// The <SimpleName>_label / <SimpleName>_known pair for one class, shared by
// the pre-handler save fallback (the same key format ItemStatusHandler uses).
spd::String defaultLabel(const spd::String& itemCls) {
	const std::vector<const char*>& classes =
		Generator::info(Generator::Category::RING).classes;
	for (size_t i = 0; i < classes.size() && i < 12; i++) {
		if (itemCls == spd::String(classes[i])) return spd::String(kGems[i]);
	}
	return spd::String("garnet");
}

void saveFallback(spd::Bundle& bundle, const spd::String& itemCls) {
	const spd::String itemName = itemStatusSimpleName(itemCls);
	bundle.putString((itemName.str() + "_label").c_str(),
	                 defaultLabel(itemCls).c_str());
	bundle.putBool((itemName.str() + "_known").c_str(),
	               knownClasses().count(itemCls.str()) != 0);
}

// Java's `handler != null && handler.isKnown(this)`, with the pre-handler
// fallback set standing in for the handler (see Ring.h).
bool handlerKnown(const Ring& item) {
	if (handlerSlot() != nullptr) return handlerSlot()->isKnown(item);
	return knownClasses().count(item.javaClassName()) != 0;
}

}  // namespace

Ring::Ring() {
	// Static-archive linkage anchors (see the extern block above): a read of
	// each volatile pointer keeps the optimiser from discarding the reference,
	// so every RingOf*.cpp object file is linked in.
	(void)kLinkRingOfAccuracy;
	(void)kLinkRingOfArcana;
	(void)kLinkRingOfElements;
	(void)kLinkRingOfEnergy;
	(void)kLinkRingOfEvasion;
	(void)kLinkRingOfForce;
	(void)kLinkRingOfFuror;
	(void)kLinkRingOfHaste;
	(void)kLinkRingOfMight;
	(void)kLinkRingOfSharpshooting;
	(void)kLinkRingOfTenacity;
	(void)kLinkRingOfWealth;

	// Java (:101-104): super(); reset();
	reset();
}

// Java (:106-113).
void Ring::anonymize() {
	if (!isKnown()) {
		image_ = sprites::ItemSpriteSheet::RING_HOLDER;
	}
	anonymous = true;
}

int32_t Ring::image() const {
	if (image_ != 0) {
		return image_;
	}
	ItemStatusHandler<Ring>* const handler = handlerSlot().get();
	if (handler != nullptr && handler->contains(*this)) {
		return handler->image(*this);
	}
	return sprites::ItemSpriteSheet::RING_GARNET;
}

// Java (:115-125).
void Ring::reset() {
	Item::reset();
	levelsToID = 1.0f;
	ItemStatusHandler<Ring>* const handler = handlerSlot().get();
	if (handler != nullptr && handler->contains(*this)) {
		image_ = handler->image(*this);
		gem = handler->label(*this);
	} else {
		image_ = 0;
		gem = spd::String("garnet");
	}
}

// Java (:80-99): the global handler's lifecycle and save block.
void Ring::initGems() {
	// Java: handler = new ItemStatusHandler<>(classes, gems). The shuffle
	// draws from Random exactly like Java; the sprite ids in gemImages() are 0
	// because ItemSpriteSheet is unported.
	handlerSlot().reset(new ItemStatusHandler<Ring>(ringClasses(), gemImages()));
	knownClasses().clear();
}

void Ring::clearGems() {
	handlerSlot().reset();
}

void Ring::save(spd::Bundle& bundle) {
	if (handlerSlot() != nullptr) {
		handlerSlot()->save(bundle);
		return;
	}
	// Pre-handler fallback (see Ring.h): same keys, deterministic labels.
	for (const char* const name : Generator::info(Generator::Category::RING).classes) {
		saveFallback(bundle, spd::String(name));
	}
}

void Ring::saveSelectively(spd::Bundle& bundle,
                           const spd::ArrayList<spd::Ref<Item>>& items) {
	// Java (:92-94): handler.saveSelectively(bundle, items) -- exact class
	// match against Generator.Category.RING.classes.
	if (handlerSlot() != nullptr) {
		handlerSlot()->saveSelectively(bundle, items);
		return;
	}
	const std::vector<const char*>& classes =
		Generator::info(Generator::Category::RING).classes;
	for (const spd::Ref<Item>& item : items) {
		for (const char* const name : classes) {
			if (std::strcmp(item->javaClassName(), name) == 0) {
				saveFallback(bundle, spd::String(name));
				break;
			}
		}
	}
}

void Ring::restore(spd::Bundle& bundle) {
	// Java: handler = new ItemStatusHandler<>(classes, gems, bundle). The
	// constructor re-randomises any class the bundle has no label for, exactly
	// like Java, so this also consumes Random draws.
	handlerSlot().reset(
		new ItemStatusHandler<Ring>(ringClasses(), gemImages(), bundle));
	knownClasses().clear();
}

// Java (:280-289).
spd::HashSet<ItemStatusKey> Ring::getKnown() {
	if (handlerSlot() != nullptr) return handlerSlot()->known();
	spd::HashSet<ItemStatusKey> known;
	for (const char* const name : Generator::info(Generator::Category::RING).classes) {
		if (knownClasses().count(name) != 0) known.add(std::string(name));
	}
	return known;
}

spd::HashSet<ItemStatusKey> Ring::getUnknown() {
	if (handlerSlot() != nullptr) return handlerSlot()->unknown();
	spd::HashSet<ItemStatusKey> result;
	for (const char* const name : Generator::info(Generator::Category::RING).classes) {
		if (knownClasses().count(name) == 0) result.add(std::string(name));
	}
	return result;
}

bool Ring::allKnown() {
	if (handlerSlot() != nullptr) {
		return handlerSlot()->known().size() ==
		       static_cast<int>(
		           Generator::info(Generator::Category::RING).classes.size());
	}
	int32_t count = 0;
	for (const char* const name : Generator::info(Generator::Category::RING).classes) {
		if (knownClasses().count(name) != 0) count++;
	}
	return count >= static_cast<int32_t>(
		Generator::info(Generator::Category::RING).classes.size());
}

// Java (:154-156).
bool Ring::isKnown() const {
	return anonymous || handlerKnown(*this);
}

// Java (:158-169).
void Ring::setKnown() {
	if (!anonymous) {
		if (!isKnown()) {
			if (handlerSlot() != nullptr) {
				handlerSlot()->know(*this);
			} else {
				knownClasses().insert(javaClassName());
			}
		}
		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
			// Java (:164-167): Catalog.setSeen(getClass()) and
			// Statistics.itemTypesDiscovered.add(getClass()).
			const spd::Class* const cls = spd::findClass(javaClassName());
			if (cls == nullptr) {
				spd::javaLog(
					"Ring::setKnown: no C++ class registered for %s",
					javaClassName());
			} else {
				journal::Catalog::setSeen(cls);
				Statistics::itemTypesDiscovered.add(cls);
			}
		}
	}
}

// Java (:127-134).
void Ring::activate(actors::Char* ch) {
	if (buff_ != nullptr) {
		buff_->detach();
		buff_ = nullptr;
	}
	buff_ = buff();
	if (buff_ != nullptr) {
		if (ch == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Ring::activate: ch is null (Java NPE'd at "
				"buff.attachTo, Ring.java:133)");
		}
		buff_->ring_ = this;
		buff_->attachTo(*ch);
	}
}

// Java (:136-152).
bool Ring::doUnequip(actors::hero::Hero* hero, bool collect, bool single) {
	if (KindofMisc::doUnequip(hero, collect, single)) {
		if (buff_ != nullptr) {
			buff_->detach();
			buff_ = nullptr;
		}
		return true;
	}
	return false;
}

// Java (:171-174). Java asks Ring.class (not this class) for the gem text.
spd::String Ring::name() {
	if (isKnown()) return Item::name();
	ItemStatusHandler<Ring>* const handler = handlerSlot().get();
	const spd::String label =
	    (handler != nullptr && handler->contains(*this)) ? handler->label(*this)
	                                                     : gem;
	return messages::Messages::get(staticMessageClass(), label);
}

// Java (:176-179).
spd::String Ring::desc() {
	return isKnown()
	           ? Item::desc()
	           : messages::Messages::get(messageClass(), "unknown_desc");
}

// Java (:181-209). The local is `text`, not Java's `desc`: C++ has no
// separate method namespace, so `desc = desc()` would not compile.
spd::String Ring::info() {
	spd::String text;
	if (anonymous && !isKnown()) {
		text = desc();
	} else {
		text = Item::info();
	}

	actors::hero::Hero* const hero =
		Dungeon::hero != nullptr ? Dungeon::hero.get() : nullptr;
	if (cursed && isEquipped(hero)) {
		text = text + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "cursed_worn");
	} else if (cursed && cursedKnown) {
		text = text + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "curse_known");
	} else if (!isIdentified() && cursedKnown) {
		text = text + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "not_cursed");
	}

	if (isKnown()) {
		text = text + spd::String("\n\n") + statsInfo();
	}
	return text;
}

// Java (:211-213).
spd::String Ring::statsInfo() {
	return spd::String();
}

// Java (:215-225): each returns null in Java; the empty String is the port's
// null (the Buff::heroMessage rule).
spd::String Ring::upgradeStat1(int32_t level) {
	(void)level;
	return spd::String();
}

spd::String Ring::upgradeStat2(int32_t level) {
	(void)level;
	return spd::String();
}

spd::String Ring::upgradeStat3(int32_t level) {
	(void)level;
	return spd::String();
}

// Java (:227-236).
Item& Ring::upgrade() {
	Item::upgrade();
	if (com::watabou::utils::Random::Int(3) == 0) {
		cursed = false;
	}
	return *this;
}

// Java (:238-241).
bool Ring::isIdentified() {
	return Item::isIdentified() && isKnown();
}

// Java (:243-248).
Item& Ring::identify(bool byHero) {
	setKnown();
	levelsToID = 0;
	return Item::identify(byHero);
}

// Java (:250-252).
void Ring::setIDReady() {
	levelsToID = -1;
}

// Java (:254-256).
bool Ring::readyToIdentify() {
	return !isIdentified() && levelsToID <= 0;
}

// Java (:258-278).
Item& Ring::random() {
	// +0: 66.67% (2/3), +1: 26.67% (4/15), +2: 6.67% (1/15).
	int n = 0;
	if (com::watabou::utils::Random::Int(3) == 0) {
		n++;
		if (com::watabou::utils::Random::Int(5) == 0) {
			n++;
		}
	}
	level(n);
	// 30% chance to be cursed.
	if (com::watabou::utils::Random::Float() < 0.3f) {
		cursed = true;
	}
	return *this;
}

// Java (:292-309).
int Ring::value() {
	int price = 75;
	if (cursed && cursedKnown) {
		price /= 2;
	}
	if (levelKnown) {
		if (level() > 0) {
			price *= (level() + 1);
		} else if (level() < 0) {
			price /= (1 - level());
		}
	}
	if (price < 1) {
		price = 1;
	}
	return price;
}

// Java (:311-313): the ring-glyph SEAM. Java returns null by default.
spd::Ref<Ring::RingBuff> Ring::buff() {
	return nullptr;
}

// Java (:317-327).
void Ring::storeInBundle(spd::Bundle& bundle) const {
	KindofMisc::storeInBundle(bundle);
	bundle.putFloat(kLevelsToID, levelsToID);
}

void Ring::restoreFromBundle(spd::Bundle& bundle) {
	KindofMisc::restoreFromBundle(bundle);
	levelsToID = bundle.getFloat(kLevelsToID);
}

// Java (:329-346).
void Ring::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	if (isIdentified() || !isEquipped(hero)) {
		return;
	}
	levelPercent *= actors::hero::talent::itemIDSpeedFactor(*hero, *this);
	// Becomes IDed after 1 level.
	levelsToID -= levelPercent;
	if (levelsToID <= 0) {
		// ShardOfOblivion::passiveIDDisabled() -- the trinket is unported;
		// with no trinket equipped it is false, Java's default.
		identify();
		// Java (:342-343): GLog.p(Messages.get(Ring.class, "identify"));
		// Badges.validateItemLevelAquired(this).
		utils::GLog::p(
			messages::Messages::get(staticMessageClass(), "identify"));
		Badges::validateItemLevelAquired(*this);
	}
}

// Java (:348-355).
int Ring::buffedLvl() {
	int lvl = Item::buffedLvl();
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kEnhancedRingsName) != nullptr) {
		// Java: lvl++ while EnhancedRings is active.
		lvl++;
	}
	return lvl;
}

// Java (:357-371).
int Ring::getBonus(actors::Char& target, const char* ringBuffClassName) {
	if (target.buff(kMagicImmuneName) != nullptr) {
		return 0;
	}
	int bonus = 0;
	for (const spd::Ref<actors::buffs::Buff>& b :
	     target.buffs(ringBuffClassName)) {
		// Java's generic for-each guarantees the type; -fno-rtti has no
		// dynamic_cast, so the name contract is the cast (Buff.h's policy).
		RingBuff* const rb = static_cast<RingBuff*>(b.get());
		bonus += rb->level();
	}
	// Java (:363-369): while no real ring buff is active, Spirit Form's
	// imbued ring contributes its solo bonus for the matching buff class.
	if (bonus == 0) {
		const spd::Ref<actors::buffs::Buff> spiritRaw =
			target.buff(kSpiritFormBuffName);
		if (spiritRaw != nullptr) {
			Ring* const spiritRing = asSpiritForm(spiritRaw).ring();
			if (spiritRing != nullptr &&
			    spiritRing->buffClassName != nullptr &&
			    std::strcmp(spiritRing->buffClassName,
			                ringBuffClassName) == 0) {
				bonus += spiritRing->soloBonus();
			}
		}
	}
	return bonus;
}

// Java (:373-386).
int Ring::getBuffedBonus(actors::Char& target, const char* ringBuffClassName) {
	if (target.buff(kMagicImmuneName) != nullptr) {
		return 0;
	}
	int bonus = 0;
	for (const spd::Ref<actors::buffs::Buff>& b :
	     target.buffs(ringBuffClassName)) {
		RingBuff* const rb = static_cast<RingBuff*>(b.get());
		bonus += rb->buffedLvl();
	}
	// Java (:379-385): the same Spirit Form fallback, with the buffed bonus.
	if (bonus == 0) {
		const spd::Ref<actors::buffs::Buff> spiritRaw =
			target.buff(kSpiritFormBuffName);
		if (spiritRaw != nullptr) {
			Ring* const spiritRing = asSpiritForm(spiritRaw).ring();
			if (spiritRing != nullptr &&
			    spiritRing->buffClassName != nullptr &&
			    std::strcmp(spiritRing->buffClassName,
			                ringBuffClassName) == 0) {
				bonus += spiritRing->soloBuffedBonus();
			}
		}
	}
	return bonus;
}

// Java (:388-395).
int Ring::soloBonus() {
	if (cursed) {
		return std::min<int32_t>(0, level() - 2);
	}
	return level() + 1;
}

// Java (:397-404).
int Ring::soloBuffedBonus() {
	if (cursed) {
		return std::min(0, buffedLvl() - 2);
	}
	return buffedLvl() + 1;
}

// Java (:406-416). The raw Belongings slots are read directly: the accessors'
// lost-inventory filter is not reproduced here (LostInventory is a stub in
// this build, see Belongings.h).
int Ring::combinedBonus(actors::hero::Hero& hero) {
	int bonus = 0;
	if (hero.belongings.ring_ != nullptr &&
	    std::strcmp(hero.belongings.ring_->javaClassName(), javaClassName()) ==
	        0) {
		bonus += hero.belongings.ring_->soloBonus();
	}
	if (hero.belongings.misc_ != nullptr &&
	    std::strcmp(hero.belongings.misc_->javaClassName(), javaClassName()) ==
	        0) {
		bonus += static_cast<Ring*>(hero.belongings.misc_.get())->soloBonus();
	}
	return bonus;
}

// Java (:418-428).
int Ring::combinedBuffedBonus(actors::hero::Hero& hero) {
	int bonus = 0;
	if (hero.belongings.ring_ != nullptr &&
	    std::strcmp(hero.belongings.ring_->javaClassName(), javaClassName()) ==
	        0) {
		bonus += hero.belongings.ring_->soloBuffedBonus();
	}
	if (hero.belongings.misc_ != nullptr &&
	    std::strcmp(hero.belongings.misc_->javaClassName(), javaClassName()) ==
	        0) {
		bonus +=
			static_cast<Ring*>(hero.belongings.misc_.get())->soloBuffedBonus();
	}
	return bonus;
}

// ---------------------------------------------------------------------------
// RingBuff (:430-458)
// ---------------------------------------------------------------------------

// Java (:432-442).
bool Ring::RingBuff::attachTo(actors::Char& target) {
	if (actors::buffs::Buff::attachTo(target)) {
		// if loading in and the hero has partially spent a turn, delay 1 turn.
		if (std::strcmp(target.javaClassName(), kHeroName) == 0 &&
		    Dungeon::hero == nullptr && cooldown() == 0 &&
		    target.cooldown() > 0) {
			spend(TICK);
		}
		return true;
	}
	return false;
}

// Java (:444-448).
bool Ring::RingBuff::act() {
	spend(TICK);
	return true;
}

// Java (:450-452). The explicit outer pointer replaces the Java inner-class
// reference; an unattached RingBuff (ring_ == nullptr) has no ring to ask.
int Ring::RingBuff::level() {
	return ring_ != nullptr ? ring_->soloBonus() : 0;
}

// Java (:454-456).
int Ring::RingBuff::buffedLvl() {
	return ring_ != nullptr ? ring_->soloBuffedBonus() : 0;
}

const char* Ring::RingBuff::javaClassName() const {
	return kRingBuffName;
}

const messages::MessageClass* Ring::RingBuff::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
		&kActorClass};
	static const messages::MessageClass kRingClass{kName, &kBuffClass};
	static const messages::MessageClass kRingBuffClass{kRingBuffName,
	                                                   &kRingClass};
	return &kRingBuffClass;
}

const messages::MessageClass* Ring::RingBuff::messageClass() const {
	return staticMessageClass();
}

bool Ring::RingBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRingBuffName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Ring::javaClassName() const {
	return kName;
}

const messages::MessageClass* Ring::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindofMiscClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc",
		&kEquipableClass};
	static const messages::MessageClass kRingClass{kName, &kKindofMiscClass};
	return &kRingClass;
}

const messages::MessageClass* Ring::messageClass() const {
	return staticMessageClass();
}

bool Ring::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       KindofMisc::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). RingBuff is registered
// so the generator can emit a ring's nested buff identity: it is a concrete
// Bundlable with a default constructor (ring_ starts null).
namespace {

const bool kRegisteredRing = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring", Ring);
const bool kRegisteredRingBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff",
	Ring::RingBuff);

}  // namespace

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
