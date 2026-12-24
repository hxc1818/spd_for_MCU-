// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Stylus
// (SPN v4.0.3), implementation. Stylus.h owns the port's scope and seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Stylus.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PurpleParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Stylus";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kBackpackName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$"
	"Backpack";

}  // namespace

// Java (:47-55).
Stylus::Stylus() {
	image_ = sprites::ItemSpriteSheet::STYLUS;
	// image = ItemSpriteSheet.STYLUS -- unported asset id.
	stackable = true;
	defaultAction_ = spd::String(AC_INSCRIBE);
	bones = true;
}

// Java (:57-62).
spd::ArrayList<spd::String> Stylus::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actionList = Item::actions(hero);
	actionList.add(spd::String(AC_INSCRIBE));
	return actionList;
}

// Java (:64-75).
void Stylus::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_INSCRIBE)) {
		curUser = hero;
		// Java: GameScene.selectItem(itemSelector);
		selectItem();
	}
}

// Java's anonymous WndBag.ItemSelector (:118-141), kept as plain methods.

// Java (:121-123).
spd::String Stylus::textPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:131-133): item instanceof Armor.
bool Stylus::itemSelectable(Item& item) {
	return item.isInstanceOf(kArmorName);
}

// Java (:136-140).
void Stylus::onSelect(Item* item) {
	if (item == nullptr) {
		return;
	}
	if (!item->isInstanceOf(kArmorName)) {
		// Java's unchecked `(Armor) item` cast throws ClassCastException.
		spd::throwJavaException(
			"ClassCastException",
			"Stylus::onSelect: %s is not an Armor", item->javaClassName());
	}
	inscribe(static_cast<armor::Armor&>(*item));
}

// Java: GameScene.selectItem(itemSelector).
void Stylus::selectItem() {
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(Stylus& stylus) : stylus_(stylus) {}

		std::string textPrompt() override { return stylus_.textPrompt().str(); }

		const spd::Class* preferredBag() override {
			return spd::findClass(kBackpackName);
		}

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Stylus::Selector::itemSelectable: item is null "
					"(Java NPE'd in itemSelectable)");
			}
			return stylus_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override {
			stylus_.onSelect(item.get());
		}

	private:
		Stylus& stylus_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// Java (:77-80).
bool Stylus::isUpgradable() {
	return false;
}

// Java (:82-85).
bool Stylus::isIdentified() {
	return true;
}

// Java (:87-111). The pre-check half, factored out for the unit test.
bool Stylus::canInscribe(armor::Armor& armor) const {
	if (!armor.cursedKnown) {
		utils::GLog::w(messages::Messages::get(messageClass(), "identify"));
		return false;
	}
	if (armor.cursed || armor.hasCurseGlyph()) {
		utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
		return false;
	}
	return true;
}

// Java (:87-111).
void Stylus::inscribe(armor::Armor& armor) {
	if (!canInscribe(armor)) {
		return;
	}

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stylus::inscribe: curUser is null (Java NPE'd at "
			"curUser.belongings, Stylus.java:97)");
	}

	// Java: detach(curUser.belongings.backpack) (:97).
	detach(&curUser->belongings.backpack);
	// Java: Catalog.countUse(getClass()) (:98).
	journal::Catalog::countUse(spd::findClass(kName));

	// Java: GLog.w(Messages.get(this, "inscribed")) (:100).
	utils::GLog::w(messages::Messages::get(messageClass(), "inscribed"));

	inscribeGlyph(armor);

	// Java (:104-107): curUser.sprite.operate(curUser.pos);
	//   curUser.sprite.centerEmitter().start(PurpleParticle.BURST, 0.05f, 10);
	//   Enchanting.show(curUser, armor);
	//   Sample.INSTANCE.play(Assets.Sounds.BURNING);
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(curUser->pos);
		watabou::noosa::particles::Emitter* const emitter =
			curUser->sprite->centerEmitter();
		if (emitter != nullptr) {
			emitter->start(effects::particles::PurpleParticle::BURST, 0.05f,
			               10);
		}
		effects::Enchanting::show(*curUser, armor);
		watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
	}

	curUser->spend(TIME_TO_INSCRIBE);
	curUser->busy();
}

// Java (:103): armor.inscribe().
void Stylus::inscribeGlyph(armor::Armor& armor) {
	armor.inscribe();
}

// Java (:113-116).
int Stylus::value() {
	return 30 * quantity();
}

const char* Stylus::javaClassName() const {
	return kName;
}

const messages::MessageClass* Stylus::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kStylusClass{kName, &kItemClass};
	return &kStylusClass;
}

const messages::MessageClass* Stylus::messageClass() const {
	return staticMessageClass();
}

bool Stylus::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStylus = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Stylus", Stylus);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
