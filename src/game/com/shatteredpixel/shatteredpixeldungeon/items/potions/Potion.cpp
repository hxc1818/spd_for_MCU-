// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// Potion (SPN v4.0.3), implementation. Potion.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kExoticPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
// Nested classes use Java's binary name ('$'): the registry and Messages are
// both keyed by it.
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion$PlaceHolder";

// Java's mustThrowPots / canThrowPots (:108-134) are Class sets. With no RTTI
// the port's identity is the JVM binary name, so the sets are name lists; the
// exotic/elixir/brew entries name classes this build has not ported yet, which
// is fine -- a name that cannot be constructed is simply never matched.
const char* const kAquaBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew";
const char* const kPotionOfStormClouds =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfStormClouds";
const char* const kBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";

// Java: private static final float TIME_TO_DRINK = 1f; (:89).
constexpr float TIME_TO_DRINK = 1.0f;

// Buff statics take a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the PotionOfHealing.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Potion: %s has no shared owner, so the Buff statics cannot take "
			"a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java's getClass() identity for the Catalog/Statistics/talent hooks: the
// registry entry of this item's JVM binary name (-fno-rtti). A missing entry
// is logged and skipped, like Potion::setKnown's lookup.
const spd::Class* classOf(const Potion& item) {
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	if (cls == nullptr) {
		spd::javaLog("Potion: no C++ class registered for %s",
		             item.javaClassName());
	}
	return cls;
}

bool oneOf(const char* name, std::initializer_list<const char*> names) {
	for (const char* candidate : names) {
		if (std::strcmp(name, candidate) == 0) return true;
	}
	return false;
}

// Java (:108-122).
bool mustThrow(const char* name) {
	return oneOf(name, {
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfToxicGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfLiquidFlame",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfParalyticGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfFrost",
		// exotic
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfCorrosiveGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfSnapFreeze",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfShroudingFog",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfStormClouds",
	});
}

// Java (:124-134).
bool canThrow(const char* name) {
	return oneOf(name, {
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfPurity",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfLevitation",
		// exotic
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfCleansing",
		// elixirs
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
		"ElixirOfHoneyedHealing",
	});
}

// Java (:91-106): the colour labels, in the Java LinkedHashMap's order. The
// sprite ids are unported, so the handler's image map maps every label to 0.
const char* const kColors[] = {
	"crimson", "amber",      "golden", "jade",     "turquoise", "azure",
	"indigo",  "magenta",    "bistre", "charcoal", "silver",    "ivory",
};

// Java: protected static ItemStatusHandler<Potion> handler; (:136).
std::unique_ptr<ItemStatusHandler<Potion>>& handlerSlot() {
	static std::unique_ptr<ItemStatusHandler<Potion>> handler;
	return handler;
}

// Pre-handler fallback (see Potion.h): ItemStatusHandler.known, keyed by JVM
// binary name. Used until initColors()/restore() installs the global handler.
std::set<std::string>& knownClasses() {
	static std::set<std::string> known;
	return known;
}

// The handler's class list is Generator.Category.POTION.classes, in order.
spd::ArrayList<spd::String> potionClasses() {
	spd::ArrayList<spd::String> classes;
	for (const char* const name : Generator::info(Generator::Category::POTION).classes) {
		classes.add(spd::String(name));
	}
	return classes;
}

// The handler's label -> sprite image map, in Java's insertion order (:91-106).
spd::HashMap<ItemStatusKey, int32_t> colourImages() {
	spd::HashMap<ItemStatusKey, int32_t> images;
	images.put(std::string("crimson"), sprites::ItemSpriteSheet::POTION_CRIMSON);
	images.put(std::string("amber"), sprites::ItemSpriteSheet::POTION_AMBER);
	images.put(std::string("golden"), sprites::ItemSpriteSheet::POTION_GOLDEN);
	images.put(std::string("jade"), sprites::ItemSpriteSheet::POTION_JADE);
	images.put(std::string("turquoise"), sprites::ItemSpriteSheet::POTION_TURQUOISE);
	images.put(std::string("azure"), sprites::ItemSpriteSheet::POTION_AZURE);
	images.put(std::string("indigo"), sprites::ItemSpriteSheet::POTION_INDIGO);
	images.put(std::string("magenta"), sprites::ItemSpriteSheet::POTION_MAGENTA);
	images.put(std::string("bistre"), sprites::ItemSpriteSheet::POTION_BISTRE);
	images.put(std::string("charcoal"), sprites::ItemSpriteSheet::POTION_CHARCOAL);
	images.put(std::string("silver"), sprites::ItemSpriteSheet::POTION_SILVER);
	images.put(std::string("ivory"), sprites::ItemSpriteSheet::POTION_IVORY);
	return images;
}

// The <SimpleName>_label / <SimpleName>_known pair for one class, shared by
// the pre-handler save fallback (the same key format ItemStatusHandler uses).
spd::String defaultLabel(const spd::String& itemCls) {
	const std::vector<const char*>& classes =
		Generator::info(Generator::Category::POTION).classes;
	for (size_t i = 0; i < classes.size() && i < 12; i++) {
		if (itemCls == spd::String(classes[i])) return spd::String(kColors[i]);
	}
	return spd::String("crimson");
}

void saveFallback(spd::Bundle& bundle, const spd::String& itemCls) {
	const spd::String itemName = itemStatusSimpleName(itemCls);
	bundle.putString((itemName.str() + "_label").c_str(),
	                 defaultLabel(itemCls).c_str());
	bundle.putBool((itemName.str() + "_known").c_str(),
	               knownClasses().count(itemCls.str()) != 0);
}

// Java's `handler != null && handler.isKnown(this)`, with the pre-handler
// fallback set standing in for the handler (see Potion.h).
bool handlerKnown(const Potion& item) {
	if (handlerSlot() != nullptr) return handlerSlot()->isKnown(item);
	return knownClasses().count(item.javaClassName()) != 0;
}

}  // namespace

Potion::Potion() {
	// Java (:145-148).
	stackable = true;
	defaultAction_ = spd::String(AC_DRINK);
	// Java (:184-187): super(); reset();
	reset();
}

// Java (:193-196).
void Potion::anonymize() {
	if (!isKnown()) {
		image_ = sprites::ItemSpriteSheet::POTION_HOLDER;
	}
	anonymous = true;
}

ItemStatusHandler<Potion>* Potion::statusHandler() {
	return handlerSlot().get();
}

int32_t Potion::image() const {
	if (image_ != 0) {
		return image_;
	}
	ItemStatusHandler<Potion>* const handler = handlerSlot().get();
	if (handler != nullptr && handler->contains(*this)) {
		return handler->image(*this);
	}
	return sprites::ItemSpriteSheet::POTION_CRIMSON;
}

// Java (:198-208).
void Potion::reset() {
	Item::reset();
	ItemStatusHandler<Potion>* const handler = handlerSlot().get();
	if (handler != nullptr && handler->contains(*this)) {
		image_ = handler->image(*this);
		color = handler->label(*this);
	} else {
		image_ = 0;
		color = spd::String("crimson");
	}
}

// Java (:150-182): the global handler's lifecycle and save block.
void Potion::initColors() {
	// Java: handler = new ItemStatusHandler<>(classes, colors). The shuffle
	// draws from Random exactly like Java; the sprite ids in colourImages()
	// are 0 because ItemSpriteSheet is unported.
	handlerSlot().reset(
		new ItemStatusHandler<Potion>(potionClasses(), colourImages()));
	knownClasses().clear();
}

void Potion::clearColors() {
	handlerSlot().reset();
}

void Potion::save(spd::Bundle& bundle) {
	if (handlerSlot() != nullptr) {
		handlerSlot()->save(bundle);
		return;
	}
	// Pre-handler fallback (see Potion.h): same keys, deterministic labels.
	for (const char* const name : Generator::info(Generator::Category::POTION).classes) {
		saveFallback(bundle, spd::String(name));
	}
}

void Potion::saveSelectively(spd::Bundle& bundle,
                             const spd::ArrayList<spd::Ref<Item>>& items) {
	// Java (:163-177): exotic potions are saved as their regular counterpart,
	// and each class once.
	spd::ArrayList<spd::String> classes;
	for (const spd::Ref<Item>& i : items) {
		if (i->isInstanceOf(kExoticPotionName)) {
			const std::string* const regular =
				exotic::ExoticPotion::exoToReg().find(
					std::string(i->javaClassName()));
			if (regular != nullptr &&
			    !classes.contains(spd::String(regular->c_str()))) {
				classes.add(spd::String(regular->c_str()));
			}
		} else if (i->isInstanceOf(kPotionName)) {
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

void Potion::restore(spd::Bundle& bundle) {
	// Java: handler = new ItemStatusHandler<>(classes, colors, bundle). The
	// constructor re-randomises any class the bundle has no label for, exactly
	// like Java, so this also consumes Random draws.
	handlerSlot().reset(
		new ItemStatusHandler<Potion>(potionClasses(), colourImages(), bundle));
	knownClasses().clear();
}

// Java (:404-412).
spd::HashSet<ItemStatusKey> Potion::getKnown() {
	if (handlerSlot() != nullptr) return handlerSlot()->known();
	spd::HashSet<ItemStatusKey> known;
	for (const char* const name : Generator::info(Generator::Category::POTION).classes) {
		if (knownClasses().count(name) != 0) known.add(std::string(name));
	}
	return known;
}

spd::HashSet<ItemStatusKey> Potion::getUnknown() {
	if (handlerSlot() != nullptr) return handlerSlot()->unknown();
	spd::HashSet<ItemStatusKey> result;
	for (const char* const name : Generator::info(Generator::Category::POTION).classes) {
		if (knownClasses().count(name) == 0) result.add(std::string(name));
	}
	return result;
}

bool Potion::allKnown() {
	if (handlerSlot() != nullptr) {
		return handlerSlot()->known().size() ==
		       static_cast<int>(
		           Generator::info(Generator::Category::POTION).classes.size());
	}
	int32_t count = 0;
	for (const char* const name : Generator::info(Generator::Category::POTION).classes) {
		if (knownClasses().count(name) != 0) count++;
	}
	return count >= static_cast<int32_t>(
		Generator::info(Generator::Category::POTION).classes.size());
}

// Java (:210-219).
spd::String Potion::defaultAction() {
	const char* const name = javaClassName();
	if (isKnown() && mustThrow(name)) {
		return spd::String(AC_THROW);
	} else if (isKnown() && canThrow(name)) {
		return spd::String(AC_CHOOSE);
	} else {
		return spd::String(AC_DRINK);
	}
}

// Java (:221-226).
spd::ArrayList<spd::String> Potion::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_DRINK));
	return actions;
}

// Java (:228-260).
void Potion::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_CHOOSE)) {
		// Java: GameScene.show( new WndUseItem( null, this ) );
		scenes::GameScene::show(
			spd::makeRef<windows::WndUseItem>(nullptr, selfRef()));
	} else if (action.equals(AC_DRINK)) {
		if (isKnown() && mustThrow(javaClassName())) {
			// Java's anonymous WndOptions (:241-253): confirm drinking a
			// known harmful potion. The "yes" runs drink(hero).
			class DrinkOptions : public windows::WndOptions {
			public:
				DrinkOptions(spd::Ref<watabou::noosa::Image> icon,
				             const std::string& title,
				             const std::string& message,
				             const std::vector<std::string>& options,
				             spd::Ref<Item> potion,
				             actors::hero::Hero* hero)
				    : WndOptions(std::move(icon), title, message, options),
				      potion_(std::move(potion)), hero_(hero) {}

			protected:
				void onSelect(int index) override {
					if (index == 0) {
						static_cast<Potion&>(*potion_).drink(hero_);
					}
				}

			private:
				spd::Ref<Item> potion_;
				actors::hero::Hero* hero_;
			};

			scenes::GameScene::show(spd::makeRef<DrinkOptions>(
				spd::makeRef<sprites::ItemSprite>(this),
				messages::Messages::get(staticMessageClass(), "harmful").str(),
				messages::Messages::get(staticMessageClass(), "sure_drink")
					.str(),
				std::vector<std::string>{
					messages::Messages::get(staticMessageClass(), "yes").str(),
					messages::Messages::get(staticMessageClass(), "no").str()},
				selfRef(), hero));
		} else {
			drink(hero);
		}
	}
}

namespace {

// Java's anonymous WndOptions subclass in doThrow() (:269-281): the
// "beneficial potion, throw anyway?" confirmation. `hero` and the potion are
// the Java parameters the anonymous class captured (the potion as a Ref, the
// port of Java's outer reference); the qualified `potion_->Item::doThrow` is
// Java's `Potion.super.doThrow` (no virtual redispatch into Potion::doThrow
// itself).
class ThrowOptions : public windows::WndOptions {
public:
	ThrowOptions(spd::Ref<watabou::noosa::Image> icon,
	             const std::string& title, const std::string& message,
	             const std::vector<std::string>& options,
	             spd::Ref<Item> potion, actors::hero::Hero* hero)
	    : WndOptions(std::move(icon), title, message, options),
	      potion_(std::move(potion)), hero_(hero) {}

protected:
	void onSelect(int index) override {
		if (index == 0) {
			potion_->Item::doThrow(hero_);
		}
	}

private:
	spd::Ref<Item> potion_;
	actors::hero::Hero* hero_;
};

}  // namespace

// Java (:262-286).
void Potion::doThrow(actors::hero::Hero* hero) {
	if (isKnown() && !mustThrow(javaClassName()) &&
	    !canThrow(javaClassName())) {
		scenes::GameScene::show(spd::makeRef<ThrowOptions>(
			spd::makeRef<sprites::ItemSprite>(this),
			messages::Messages::get(staticMessageClass(), "beneficial").str(),
			messages::Messages::get(staticMessageClass(), "sure_throw").str(),
			std::vector<std::string>{
				messages::Messages::get(staticMessageClass(), "yes").str(),
				messages::Messages::get(staticMessageClass(), "no").str()},
			selfRef(), hero));
	} else {
		Item::doThrow(hero);
	}
}

// Java (:288-306).
void Potion::drink(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::drink: hero is null (Java NPE'd at hero.belongings, "
			"Potion.java:290)");
	}

	// Java: detach( hero.belongings.backpack ); -- the returned Ref is kept
	// alive until the end of the call (Java's caller holds the item; a
	// discarded C++ temporary could be the last owner).
	const spd::Ref<Item> detached = detach(&hero->belongings.backpack);
	(void)detached;

	hero->spend(TIME_TO_DRINK);
	hero->busy();
	apply(hero);

	// Java: Sample.INSTANCE.play( Assets.Sounds.DRINK );
	watabou::noosa::Sample::instance().play(Assets::Sounds::DRINK);

	// Java: hero.sprite.operate( hero.pos ); -- animation; a headless hero has
	// no sprite.
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}

	if (!anonymous) {
		// Java: Catalog.countUse( getClass() );
		if (const spd::Class* const cls = classOf(*this)) {
			journal::Catalog::countUse(cls);
		}
		// Java: if (Random.Float() < talentChance) Talent.onPotionUsed(
		//     curUser, curUser.pos, talentFactor );
		if (spd::game::com::watabou::utils::Random::Float() < talentChance) {
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Potion::drink: curUser is null (Java NPE'd at "
					"curUser.pos, Potion.java:303)");
			}
			actors::hero::talent::onPotionUsed(*curUser, curUser->pos,
			                                  talentFactor);
		}
	}
}

// Java (:308-330).
void Potion::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, Potion.java:310)");
	}
	if (Dungeon::level->map[static_cast<size_t>(cell)] == levels::Terrain::WELL ||
	    Dungeon::level->pit[static_cast<size_t>(cell)]) {
		Item::onThrow(cell);
	} else {
		const char* const name = javaClassName();
		// aqua brew and storm clouds specifically don't press cells.
		if (std::strcmp(name, kAquaBrew) != 0 &&
		    std::strcmp(name, kPotionOfStormClouds) != 0) {
			Dungeon::level->pressCell(cell);
		}
		shatter(cell);
		if (!anonymous &&
		    (mustThrow(name) || canThrow(name) || isInstanceOf(kBrew))) {
			// Java: Catalog.countUse( getClass() );
			if (const spd::Class* const cls = classOf(*this)) {
				journal::Catalog::countUse(cls);
			}
			// Java: if (Random.Float() < talentChance)
			//   Talent.onPotionUsed( curUser, cell, talentFactor );
			if (spd::game::com::watabou::utils::Random::Float() <
			    talentChance) {
				if (curUser == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Potion::onThrow: curUser is null (Java NPE'd at "
						"Talent.onPotionUsed, Potion.java:325)");
				}
				actors::hero::talent::onPotionUsed(*curUser, cell,
				                                  talentFactor);
			}
		}
	}
}

// Java (:332-334).
void Potion::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::apply: hero is null (Java NPE'd at hero.pos, "
			"Potion.java:333)");
	}
	shatter(hero->pos);
}

// Java (:336-342).
void Potion::shatter(int32_t cell) {
	splash(cell);
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::shatter: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Potion.java:338)");
	}
	if (static_cast<size_t>(cell) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Potion::shatter: cell %d, heroFOV length %d", cell,
			static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	if (Dungeon::level->heroFOV[static_cast<size_t>(cell)] != 0) {
		// Java: GLog.i( Messages.get(Potion.class, "shatter") );
		utils::GLog::i(messages::Messages::get(staticMessageClass(), "shatter"));
		// Java: Sample.INSTANCE.play( Assets.Sounds.SHATTER );
		watabou::noosa::Sample::instance().play(Assets::Sounds::SHATTER);
	}
}

// Java (:344-347).
void Potion::cast(actors::hero::Hero* user, int32_t dst) {
	Item::cast(user, dst);
}

// Java (:349-351).
bool Potion::isKnown() const {
	return anonymous || handlerKnown(*this);
}

// Java (:353-365).
void Potion::setKnown() {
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
					"Potion::setKnown: no C++ class registered for %s",
					javaClassName());
			} else {
				journal::Catalog::setSeen(cls);
				Statistics::itemTypesDiscovered.add(cls);
			}
		}
	}
}

// Java (:367-375).
Item& Potion::identify(bool byHero) {
	Item::identify(byHero);
	if (!isKnown()) {
		setKnown();
	}
	return *this;
}

// Java (:377-380).
spd::String Potion::name() {
	if (isKnown()) return Item::name();
	ItemStatusHandler<Potion>* const handler = handlerSlot().get();
	const spd::String label =
	    (handler != nullptr && handler->contains(*this)) ? handler->label(*this)
	                                                     : color;
	return messages::Messages::get(messageClass(), label);
}

// Java (:382-386).
spd::String Potion::info() {
	// Java: anonymous && (handler == null || !handler.isKnown(this)).
	return (anonymous && !handlerKnown(*this)) ? desc() : Item::info();
}

// Java (:388-391).
spd::String Potion::desc() {
	return isKnown()
	           ? Item::desc()
	           : messages::Messages::get(messageClass(), "unknown_desc");
}

// Java (:393-396).
bool Potion::isIdentified() {
	return isKnown();
}

// Java (:398-401).
bool Potion::isUpgradable() {
	return false;
}

// Java (:440-443).
int Potion::value() {
	return 30 * quantity();
}

// Java (:445-448).
int Potion::energyVal() {
	return 6 * quantity();
}

// Java (:415-417).
int Potion::splashColor() {
	// Java: anonymous ? 0x00AAFF : ItemSprite.pick( image, 5, 9 );
	return anonymous ? 0x00AAFF : sprites::ItemSprite::pick(image(), 5, 9);
}

// Java (:419-438).
void Potion::splash(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::splash: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.blobs, Potion.java:420)");
	}
	levels::Level& level = *Dungeon::level;
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Potion::splash: cell %d, heroFOV length %d", cell,
			static_cast<int>(level.heroFOV.size()));
	}

	// Java: Fire fire = (Fire)Dungeon.level.blobs.get( Fire.class );
	// if (fire != null) fire.clear( cell );
	if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
		const spd::Ref<actors::blobs::Blob> fire = level.blobs.get(fireClass);
		if (fire != nullptr) {
			fire->clear(cell);
		}
	}

	// Java: Char ch = Actor.findChar( cell );
	// if (ch != null && ch.alignment == Char.Alignment.ALLY) {
	//     Buff.detach( ch, Burning.class ); Buff.detach( ch, Ooze.class ); }
	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch != nullptr && ch->alignment == actors::Char::Alignment::ALLY) {
		const spd::Ref<actors::Char> target = refOf(*ch);
		actors::buffs::Buff::detach(target, kBurningName);
		actors::buffs::Buff::detach(target, kOozeName);
	}

	// Java: if (Dungeon.level.heroFOV[cell]) { ... Splash.at(...) }
	if (level.heroFOV[static_cast<size_t>(cell)] != 0) {
		if (ch != nullptr) {
			// Java: Splash.at( ch.sprite.center(), splashColor(), 5 );
			// A headless char has no sprite; the particle burst is VFX only.
			if (ch->sprite != nullptr) {
				effects::Splash::at(ch->sprite->center(), splashColor(), 5);
			}
		} else {
			effects::Splash::at(cell, splashColor(), 5);
		}
	}
}

// ---------------------------------------------------------------------------
// PlaceHolder (:450-466)
// ---------------------------------------------------------------------------

// Java (:452-455): `{ image = ItemSpriteSheet.POTION_HOLDER; }`.
Potion::PlaceHolder::PlaceHolder() {
	image_ = sprites::ItemSpriteSheet::POTION_HOLDER;
}

// Java (:457-460).
bool Potion::PlaceHolder::isSimilar(const Item& item) const {
	// Java: ExoticPotion.regToExo.containsKey( item.getClass() )
	//       || ExoticPotion.regToExo.containsValue( item.getClass() );
	const auto& map = exotic::ExoticPotion::regToExo();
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

// Java (:462-465).
spd::String Potion::PlaceHolder::info() {
	return spd::String();
}

const char* Potion::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Potion::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kPotionClass{
		kName, &kItemClass};
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, &kPotionClass};
	return &kPlaceHolderClass;
}

const messages::MessageClass* Potion::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Potion::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Potion::javaClassName() const {
	return kName;
}

const messages::MessageClass* Potion::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kPotionClass{kName, &kItemClass};
	return &kPotionClass;
}

const messages::MessageClass* Potion::messageClass() const {
	return staticMessageClass();
}

bool Potion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion", Potion);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion$PlaceHolder",
	Potion::PlaceHolder);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
