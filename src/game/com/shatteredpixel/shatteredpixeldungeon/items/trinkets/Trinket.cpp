// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// Trinket (SPN v4.0.3), implementation. Trinket.h owns the port's scope, its
// seams and its refusals.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket$"
	"PlaceHolder";

}  // namespace

// Java's instance initializer (:35-39). `image = ItemSpriteSheet.X` is an
// unported asset id (the Dagger policy).
Trinket::Trinket() {
	levelKnown = true;
	unique = true;
}

// Java (:41-44).
bool Trinket::isUpgradable() {
	return false;
}

// Java (:48-60). The Class parameter is the JVM binary name.
int32_t Trinket::trinketLevel(const char* trinketType) {
	if (Dungeon::hero == nullptr) {
		return -1;
	}
	// Java also checks belongings == null; the port's Belongings is a value
	// member of Hero, so it can never be null.
	const spd::Ref<Item> trinket = Dungeon::hero->belongings.getItem(trinketType);
	if (trinket != nullptr) {
		return trinket->buffedLvl();
	}
	return -1;
}

// Java (:62-67).
spd::String Trinket::info() {
	spd::String info = Item::info();
	info = info + spd::String("\n\n") + statsDesc();
	return info;
}

// Java (:71-73).
int Trinket::energyVal() {
	return 5;
}

// Java keeps Item's buffedLvl() (:383-393): it only differs from level()
// when the hero has the Degrade debuff. Degrade is not ported, so the
// reachable branch is exactly level(); calling Item::buffedLvl() would abort
// loudly as soon as a Hero exists.
int Trinket::buffedLvl() {
	return level();
}

// Java (:75-79).
void Trinket::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	// for pre-2.5 saves
	levelKnown = true;
	cursedKnown = true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Trinket::javaClassName() const {
	return kName;
}

const messages::MessageClass* Trinket::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Trinket::messageClass() const {
	return staticMessageClass();
}

bool Trinket::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// PlaceHolder (Java :81-107).
// ---------------------------------------------------------------------------

Trinket::PlaceHolder::PlaceHolder() {
	image_ = sprites::ItemSpriteSheet::TRINKET_HOLDER;
}

// Java (:87-90).
int32_t Trinket::PlaceHolder::upgradeEnergyCost() {
	return 0;
}

// Java (:92-95): `item instanceof Trinket`.
bool Trinket::PlaceHolder::isSimilar(const Item& item) const {
	return item.isInstanceOf(kName);
}

// Java (:97-100).
spd::String Trinket::PlaceHolder::info() {
	return spd::String("");
}

// Java (:102-105).
spd::String Trinket::PlaceHolder::statsDesc() {
	return spd::String("");
}

const char* Trinket::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Trinket::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kChain{
		kPlaceHolderName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Trinket::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Trinket::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). Trinket itself is
// abstract and has no registry entry.
namespace {

const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket$"
	"PlaceHolder",
	Trinket::PlaceHolder);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
