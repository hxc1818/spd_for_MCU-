// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier
// (SPN v4.0.3), implementation. PotionBandolier.h owns the port's scope and
// the unported-item note; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/PotionBandolier.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kWaterskinName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";

}  // namespace

// Java's instance initializer only sets `image` (see PotionBandolier.h); Bag's
// constructor already supplies AC_OPEN and unique = true.
PotionBandolier::PotionBandolier() {
	image_ = sprites::ItemSpriteSheet::BANDOLIER;
}

// Java (:45-47).
int32_t PotionBandolier::capacity() {
	return 19;
}

// Java (:36-43): only potions and the waterskin (and, in Java, liquid metal)
// fit; everything else is refused without consulting the base class.
bool PotionBandolier::canHold(Item* item) {
	// Java's `instanceof` is false for null, so a null item is refused here --
	// unlike Bag::canHold, which NPEs on it.
	if (item != nullptr &&
	    (item->isInstanceOf(kPotionName) ||
	     item->isInstanceOf(kWaterskinName))) {
		return Bag::canHold(item);
	}
	return false;
}

// Java (:49-52).
int PotionBandolier::value() {
	return 40;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionBandolier::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionBandolier::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kBagClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag", &kItemClass};
	static const messages::MessageClass kPotionBandolierClass{kName,
	                                                          &kBagClass};
	return &kPotionBandolierClass;
}

const messages::MessageClass* PotionBandolier::messageClass() const {
	return staticMessageClass();
}

bool PotionBandolier::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bag::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier",
	PotionBandolier);

}  // namespace

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
