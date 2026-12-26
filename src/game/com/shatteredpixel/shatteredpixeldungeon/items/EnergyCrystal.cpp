// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// EnergyCrystal (SPN v4.0.3), implementation. EnergyCrystal.h owns the
// port's scope and the skip list.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EnergyCrystal.h"

#include <cstring>
#include <string>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EnergyCrystal";

}  // namespace

// Java's instance initialiser (:38-41) and the no-arg constructor (:43-45).
EnergyCrystal::EnergyCrystal() : EnergyCrystal(1) {
	image_ = sprites::ItemSpriteSheet::ENERGY;
}

// Java (:47-49): `this.quantity = value` -- the field, not the setter.
EnergyCrystal::EnergyCrystal(int32_t value) {
	stackable = true;
	quantity_ = value;
}

// Java (:51-54): `return new ArrayList<>();`.
spd::ArrayList<spd::String> EnergyCrystal::actions(
	actors::hero::Hero* hero) {
	(void)hero;
	return spd::ArrayList<spd::String>();
}

// Java (:56-74).
bool EnergyCrystal::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EnergyCrystal::doPickUp: hero is null (Java NPE'd at "
			"hero.sprite, EnergyCrystal.java:66)");
	}

	// Java: Catalog.setSeen(getClass()); -- Catalog is unported (the same
	// journal skip as Gold::doPickUp).

	// Java: Statistics.itemTypesDiscovered.add(getClass()); -- the Class
	// object is the registry entry in this port. A missing entry can only
	// mean the registry was cleared (the real build registers this class).
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		Statistics::itemTypesDiscovered.add(cls);
	}

	// Java (:62).
	Dungeon::energy += quantity();

	// Java: GameScene.pickUp(this, pos); -- the toolbar animation only
	// (GameScene.java:1282-1284); the headless port has no toolbar.
	(void)pos;

	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			0x44CCFF, std::to_string(quantity()).c_str(),
			effects::FloatingText::ENERGY);
	}

	// Java (:67).
	hero->spendAndNext(pickupDelay());

	// Java: Sample.INSTANCE.play(Assets.Sounds.ITEM); -- audio only.

	// Java (:71).
	updateQuickslot();

	return true;
}

// Java (:76-79).
bool EnergyCrystal::isUpgradable() {
	return false;
}

// Java (:81-84).
bool EnergyCrystal::isIdentified() {
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* EnergyCrystal::javaClassName() const {
	return kName;
}

const messages::MessageClass* EnergyCrystal::staticMessageClass() {
	static const messages::MessageClass kEnergyCrystalClass{
		kName, Item::staticMessageClass()};
	return &kEnergyCrystalClass;
}

const messages::MessageClass* EnergyCrystal::messageClass() const {
	return staticMessageClass();
}

bool EnergyCrystal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredEnergyCrystal = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.EnergyCrystal",
	EnergyCrystal);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
