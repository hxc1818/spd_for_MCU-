// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// Scroll (SPN v4.0.3), implementation. Scroll.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

#include <cstddef>
#include <cstring>
#include <memory>
#include <set>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/UnstableSpellbook.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kExoticScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";
// Nested classes use Java's binary name ('$'): the registry and Messages are
// both keyed by it.
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll$PlaceHolder";

// The three buffs execute() consults (all ported): MagicImmune, Blindness and
// UnstableSpellbook's bookRecharge.
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kBookRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$bookRecharge";
// execute()'s `this instanceof ScrollOfRemoveCurse || ScrollOfAntiMagic`.
const char* const kScrollOfRemoveCurseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRemoveCurse";
const char* const kScrollOfAntiMagicName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfAntiMagic";

// Java (:73-88): the rune labels, in the Java LinkedHashMap's order. The
// sprite ids are unported, so the handler's image map maps every label to 0.
const char* const kRunes[] = {
	"KAUNAN", "SOWILO", "LAGUZ",  "YNGVI",   "GYFU",   "RAIDO",
	"ISAZ",   "MANNAZ", "NAUDIZ", "BERKANAN", "ODAL",  "TIWAZ",
};

// Java: protected static ItemStatusHandler<Scroll> handler; (:90).
std::unique_ptr<ItemStatusHandler<Scroll>>& handlerSlot() {
	static std::unique_ptr<ItemStatusHandler<Scroll>> handler;
	return handler;
}

// Pre-handler fallback (see Scroll.h): ItemStatusHandler.known, keyed by JVM
// binary name. Used until initLabels()/restore() installs the global handler.
std::set<std::string>& knownClasses() {
	static std::set<std::string> known;
	return known;
}

// The handler's class list is Generator.Category.SCROLL.classes, in order.
spd::ArrayList<spd::String> scrollClasses() {
	spd::ArrayList<spd::String> classes;
	for (const char* const name : Generator::info(Generator::Category::SCROLL).classes) {
		classes.add(spd::String(name));
	}
	return classes;
}

// The handler's label -> sprite image map, in Java's insertion order (:73-88).
spd::HashMap<ItemStatusKey, int32_t> runeImages() {
	spd::HashMap<ItemStatusKey, int32_t> images;
	images.put(std::string("KAUNAN"), sprites::ItemSpriteSheet::SCROLL_KAUNAN);
	images.put(std::string("SOWILO"), sprites::ItemSpriteSheet::SCROLL_SOWILO);
	images.put(std::string("LAGUZ"), sprites::ItemSpriteSheet::SCROLL_LAGUZ);
	images.put(std::string("YNGVI"), sprites::ItemSpriteSheet::SCROLL_YNGVI);
	images.put(std::string("GYFU"), sprites::ItemSpriteSheet::SCROLL_GYFU);
	images.put(std::string("RAIDO"), sprites::ItemSpriteSheet::SCROLL_RAIDO);
	images.put(std::string("ISAZ"), sprites::ItemSpriteSheet::SCROLL_ISAZ);
	images.put(std::string("MANNAZ"), sprites::ItemSpriteSheet::SCROLL_MANNAZ);
	images.put(std::string("NAUDIZ"), sprites::ItemSpriteSheet::SCROLL_NAUDIZ);
	images.put(std::string("BERKANAN"), sprites::ItemSpriteSheet::SCROLL_BERKANAN);
	images.put(std::string("ODAL"), sprites::ItemSpriteSheet::SCROLL_ODAL);
	images.put(std::string("TIWAZ"), sprites::ItemSpriteSheet::SCROLL_TIWAZ);
	return images;
}

// The <SimpleName>_label / <SimpleName>_known pair for one class, shared by
// the pre-handler save fallback (the same key format ItemStatusHandler uses).
// The label is the category order's rune -- the random assignment belongs to
// the uninitialised handler.
spd::String defaultLabel(const spd::String& itemCls) {
	const std::vector<const char*>& classes =
		Generator::info(Generator::Category::SCROLL).classes;
	for (size_t i = 0; i < classes.size() && i < 12; i++) {
		if (itemCls == spd::String(classes[i])) return spd::String(kRunes[i]);
	}
	return spd::String("KAUNAN");
}

void saveFallback(spd::Bundle& bundle, const spd::String& itemCls) {
	const spd::String itemName = itemStatusSimpleName(itemCls);
	bundle.putString((itemName.str() + "_label").c_str(),
	                 defaultLabel(itemCls).c_str());
	bundle.putBool((itemName.str() + "_known").c_str(),
	               knownClasses().count(itemCls.str()) != 0);
}

// Java's `handler != null && handler.isKnown(this)`, with the pre-handler
// fallback set standing in for the handler (see Scroll.h).
bool handlerKnown(const Scroll& item) {
	if (handlerSlot() != nullptr) return handlerSlot()->isKnown(item);
	return knownClasses().count(item.javaClassName()) != 0;
}

// Java's getClass() identity for the Catalog/talent hooks: the registry entry
// of this item's JVM binary name (-fno-rtti). A missing entry is logged and
// skipped, like Scroll::setKnown's lookup.
const spd::Class* classOf(const Scroll& item) {
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	if (cls == nullptr) {
		spd::javaLog("Scroll: no C++ class registered for %s",
		             item.javaClassName());
	}
	return cls;
}

}  // namespace

Scroll::Scroll() {
	// Java (:99-102).
	stackable = true;
	defaultAction_ = spd::String(AC_READ);
	// Java (:138-141): super(); reset();
	reset();
}

// Java (:147-150).
void Scroll::anonymize() {
	if (!isKnown()) {
		image_ = sprites::ItemSpriteSheet::SCROLL_HOLDER;
	}
	anonymous = true;
}

ItemStatusHandler<Scroll>* Scroll::statusHandler() {
	return handlerSlot().get();
}

int32_t Scroll::image() const {
	if (image_ != 0) {
		return image_;
	}
	ItemStatusHandler<Scroll>* const handler = handlerSlot().get();
	if (handler != nullptr && handler->contains(*this)) {
		return handler->image(*this);
	}
	return sprites::ItemSpriteSheet::SCROLL_KAUNAN;
}

// Java (:153-163).
void Scroll::reset() {
	Item::reset();
	ItemStatusHandler<Scroll>* const handler = handlerSlot().get();
	if (handler != nullptr && handler->contains(*this)) {
		image_ = handler->image(*this);
		rune = handler->label(*this);
	} else {
		image_ = 0;
		rune = spd::String("KAUNAN");
	}
}

// Java (:104-136): the global handler's lifecycle and save block.
void Scroll::initLabels() {
	// Java: handler = new ItemStatusHandler<>(classes, runes). The shuffle
	// draws from Random exactly like Java; the sprite ids in runeImages() are
	// 0 because ItemSpriteSheet is unported.
	handlerSlot().reset(new ItemStatusHandler<Scroll>(scrollClasses(), runeImages()));
	knownClasses().clear();
}

void Scroll::clearLabels() {
	handlerSlot().reset();
}

void Scroll::save(spd::Bundle& bundle) {
	if (handlerSlot() != nullptr) {
		handlerSlot()->save(bundle);
		return;
	}
	// Pre-handler fallback (see Scroll.h): same keys, deterministic labels.
	for (const char* const name : Generator::info(Generator::Category::SCROLL).classes) {
		saveFallback(bundle, spd::String(name));
	}
}

void Scroll::saveSelectively(spd::Bundle& bundle,
                             const spd::ArrayList<spd::Ref<Item>>& items) {
	// Java (:117-131): exotic scrolls are saved as their regular counterpart,
	// and each class once.
	spd::ArrayList<spd::String> classes;
	for (const spd::Ref<Item>& i : items) {
		if (i->isInstanceOf(kExoticScrollName)) {
			const std::string* const regular =
				exotic::ExoticScroll::exoToReg().find(
					std::string(i->javaClassName()));
			if (regular != nullptr && !classes.contains(spd::String(regular->c_str()))) {
				classes.add(spd::String(regular->c_str()));
			}
		} else if (i->isInstanceOf(kScrollName)) {
			if (!classes.contains(spd::String(i->javaClassName()))) {
				classes.add(spd::String(i->javaClassName()));
			}
		}
	}
	if (handlerSlot() != nullptr) {
		handlerSlot()->saveClassesSelectively(bundle, classes);
		return;
	}
	for (const spd::String& cls : classes) {
		saveFallback(bundle, cls);
	}
}

void Scroll::restore(spd::Bundle& bundle) {
	// Java: handler = new ItemStatusHandler<>(classes, runes, bundle). The
	// constructor re-randomises any class the bundle has no label for, exactly
	// like Java, so this also consumes Random draws.
	handlerSlot().reset(
		new ItemStatusHandler<Scroll>(scrollClasses(), runeImages(), bundle));
	knownClasses().clear();
}

// Java (:266-274).
spd::HashSet<ItemStatusKey> Scroll::getKnown() {
	if (handlerSlot() != nullptr) return handlerSlot()->known();
	spd::HashSet<ItemStatusKey> known;
	for (const char* const name : Generator::info(Generator::Category::SCROLL).classes) {
		if (knownClasses().count(name) != 0) known.add(std::string(name));
	}
	return known;
}

spd::HashSet<ItemStatusKey> Scroll::getUnknown() {
	if (handlerSlot() != nullptr) return handlerSlot()->unknown();
	spd::HashSet<ItemStatusKey> result;
	for (const char* const name : Generator::info(Generator::Category::SCROLL).classes) {
		if (knownClasses().count(name) == 0) result.add(std::string(name));
	}
	return result;
}

bool Scroll::allKnown() {
	if (handlerSlot() != nullptr) {
		return handlerSlot()->known().size() ==
		       static_cast<int>(
		           Generator::info(Generator::Category::SCROLL).classes.size());
	}
	int32_t count = 0;
	for (const char* const name : Generator::info(Generator::Category::SCROLL).classes) {
		if (knownClasses().count(name) != 0) count++;
	}
	return count >= static_cast<int32_t>(
		Generator::info(Generator::Category::SCROLL).classes.size());
}

// Java (:211-213).
bool Scroll::isKnown() const {
	return anonymous || handlerKnown(*this);
}

// Java (:215-227).
void Scroll::setKnown() {
	if (!anonymous) {
		if (!isKnown()) {
			if (handlerSlot() != nullptr) {
				handlerSlot()->know(*this);
			} else {
				knownClasses().insert(javaClassName());
			}
			updateQuickslot();
		}
		// Java dereferences Dungeon.hero here; the null guard is the
		// headless convention Ring::setKnown already uses (no hero = nothing
		// to record).
		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
			// Java: Catalog.setSeen(getClass()) and
			// Statistics.itemTypesDiscovered.add(getClass()). The Class
			// object is the registry entry in this port (-fno-rtti), guarded
			// and reported like Ring::setKnown's lookup.
			const spd::Class* const cls = spd::findClass(javaClassName());
			if (cls == nullptr) {
				spd::javaLog(
					"Scroll::setKnown: no C++ class registered for %s",
					javaClassName());
			} else {
				journal::Catalog::setSeen(cls);
				Statistics::itemTypesDiscovered.add(cls);
			}
		}
	}
}

// Java (:165-170).
spd::ArrayList<spd::String> Scroll::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_READ));
	return actions;
}

// Java (:172-192).
void Scroll::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_READ)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Scroll::execute: hero is null (Java NPE'd at hero.buff, "
				"Scroll.java:179)");
		}
		if (hero->buff(kMagicImmuneName) != nullptr) {
			// Java: GLog.w( Messages.get(this, "no_magic") );
			utils::GLog::w(
				messages::Messages::get(messageClass(), "no_magic"));
		} else if (hero->buff(kBlindnessName) != nullptr) {
			// Java: GLog.w( Messages.get(this, "blinded") );
			utils::GLog::w(
				messages::Messages::get(messageClass(), "blinded"));
		} else if (const spd::Ref<actors::buffs::Buff> book =
		               hero->buff(kBookRechargeName);
		           book != nullptr &&
		           static_cast<items::artifacts::Artifact::ArtifactBuff*>(
		               book.get())
		               ->isCursed() &&
		           !isInstanceOf(kScrollOfRemoveCurseName) &&
		           !isInstanceOf(kScrollOfAntiMagicName)) {
			// Java: GLog.n( Messages.get(this, "cursed") );
			utils::GLog::n(messages::Messages::get(messageClass(), "cursed"));
		} else {
			doRead();
		}
	}
}

// Java (:194). Abstract in Java; the generated scrolls inherit this.
void Scroll::doRead() {
	unportedMethod("Scroll::doRead", "the scroll effect");
}

// Java (:196-209).
void Scroll::readAnimation() {
	// Java: Invisibility.dispel();
	actors::buffs::Invisibility::dispel();
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Scroll::readAnimation: curUser is null (Java NPE'd at "
			"curUser.spend, Scroll.java:198)");
	}
	curUser->spend(TIME_TO_READ);
	curUser->busy();
	// Java: ((HeroSprite)curUser.sprite).read(); -- the hero's sprite is
	// always a HeroSprite in the real game; headless has none.
	if (curUser->sprite != nullptr) {
		static_cast<actors::sprites::HeroSprite*>(curUser->sprite)->read();
	}

	if (!anonymous) {
		// Java: Catalog.countUse( getClass() );
		if (const spd::Class* const cls = classOf(*this)) {
			journal::Catalog::countUse(cls);
		}
	}
	// Java: if (Random.Float() < talentChance) Talent.onScrollUsed(
	//     curUser, curUser.pos, talentFactor, getClass() );
	if (spd::game::com::watabou::utils::Random::Float() < talentChance) {
		actors::hero::talent::onScrollUsed(*curUser, curUser->pos,
		                                  talentFactor, classOf(*this));
	}
}

// Java (:229-237).
Item& Scroll::identify(bool byHero) {
	Item::identify(byHero);
	if (!isKnown()) {
		setKnown();
	}
	return *this;
}

// Java (:239-242).
spd::String Scroll::name() {
	if (isKnown()) return Item::name();
	ItemStatusHandler<Scroll>* const handler = handlerSlot().get();
	const spd::String label =
	    (handler != nullptr && handler->contains(*this)) ? handler->label(*this)
	                                                     : rune;
	return messages::Messages::get(messageClass(), label);
}

// Java (:244-248).
spd::String Scroll::info() {
	// Java: anonymous && (handler == null || !handler.isKnown(this)).
	return (anonymous && !handlerKnown(*this)) ? desc() : Item::info();
}

// Java (:250-253).
spd::String Scroll::desc() {
	return isKnown()
	           ? Item::desc()
	           : messages::Messages::get(messageClass(), "unknown_desc");
}

// Java (:255-258).
bool Scroll::isUpgradable() {
	return false;
}

// Java (:260-263).
bool Scroll::isIdentified() {
	return isKnown();
}

// Java (:277-280).
int Scroll::value() {
	return 30 * quantity();
}

// Java (:282-285).
int Scroll::energyVal() {
	return 6 * quantity();
}

// ---------------------------------------------------------------------------
// PlaceHolder (:287-306)
// ---------------------------------------------------------------------------

// Java (:289-292): `{ image = ItemSpriteSheet.SCROLL_HOLDER; }`.
Scroll::PlaceHolder::PlaceHolder() {
	image_ = sprites::ItemSpriteSheet::SCROLL_HOLDER;
}

// Java (:293-297).
bool Scroll::PlaceHolder::isSimilar(const Item& item) const {
	// Java: ExoticScroll.regToExo.containsKey( item.getClass() )
	//       || ExoticScroll.regToExo.containsValue( item.getClass() );
	const auto& map = exotic::ExoticScroll::regToExo();
	const std::string name(item.javaClassName());
	if (map.containsKey(name)) {
		return true;
	}
	for (const auto& entry : map) {
		if (entry.value == name) {
			return true;
		}
	}
	return false;
}

// Java (:299-301): empty in Java, and empty here.
void Scroll::PlaceHolder::doRead() {}

// Java (:302-305).
spd::String Scroll::PlaceHolder::info() {
	return spd::String();
}

const char* Scroll::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Scroll::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{
		kName, &kItemClass};
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, &kScrollClass};
	return &kPlaceHolderClass;
}

const messages::MessageClass* Scroll::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Scroll::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Scroll::javaClassName() const {
	return kName;
}

const messages::MessageClass* Scroll::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kName, &kItemClass};
	return &kScrollClass;
}

const messages::MessageClass* Scroll::messageClass() const {
	return staticMessageClass();
}

bool Scroll::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScroll = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll", Scroll);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll$PlaceHolder",
	Scroll::PlaceHolder);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
