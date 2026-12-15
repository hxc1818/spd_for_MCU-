// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Stylus
// (SPN v4.0.3), implementation. Stylus.h owns the port's scope and seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Stylus.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Stylus";

}  // namespace

// Java (:47-55).
Stylus::Stylus() {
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
		// Java: GameScene.selectItem(itemSelector); -- the WndBag selector is
		// unported UI. inscribe() below is the reachable effect.
		unportedMethod("Stylus::execute(INSCRIBE)",
		               "GameScene::selectItem and WndBag::ItemSelector");
	}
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
		// GLog.w(Messages.get(this, "identify")) -- the message log is
		// unported.
		return false;
	}
	if (armor.cursed || armor.hasCurseGlyph()) {
		// GLog.w(Messages.get(this, "cursed")) -- unported.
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

	// Java: detach(curUser.belongings.backpack) (:97). Item::detachAll() is a
	// loud stub in this build, so the stylus is not consumed here.
	// Java: Catalog.countUse(getClass()) (:98) -- Catalog is unported.
	// Java: GLog.w(Messages.get(this, "inscribed")) (:100) -- GLog is
	// unported.

	inscribeGlyph(armor);

	// Java: curUser.sprite.operate(curUser.pos);
	//       curUser.sprite.centerEmitter().start(PurpleParticle.BURST, ...);
	//       Enchanting.show(curUser, armor);
	//       Sample.INSTANCE.play(Assets.Sounds.BURNING); (:104-107)
	if (curUser->sprite != nullptr) {
		unportedMethod("Stylus::inscribe",
		               "HeroSprite::operate/centerEmitter, PurpleParticle, "
		               "Enchanting and Sample");
	}

	curUser->spend(TIME_TO_INSCRIBE);
	curUser->busy();
}

// Java (:103): armor.inscribe(). Armor's own body is a loud stub because
// Glyph::random is unported -- see Armor.cpp. A test overrides this seam.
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
