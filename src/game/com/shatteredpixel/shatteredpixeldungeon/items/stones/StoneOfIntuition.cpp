// SPD-MCU -- port of ...items.stones.StoneOfIntuition. See StoneOfIntuition.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfIntuition.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
// Ring.h redeclares its nested RingBuff once (a pre-existing header warning
// this file cannot fix); silence it around the include so the stone stays
// -Wall -Wextra clean.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition";

const char* const kIntuitionUseTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfIntuition$IntuitionUseTracker";

const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

}  // namespace

// Java (:58-68):
//   if (item instanceof Ring) return !((Ring) item).isKnown();
//   else if (item instanceof Potion) return !((Potion) item).isKnown();
//   else if (item instanceof Scroll) return !((Scroll) item).isKnown();
//   return false;
//
// NOTE: isKnown() is non-virtual in the frozen Potion/Scroll/Ring APIs, so an
// ExoticPotion/ExoticScroll reached through its base reference answers with the
// base flag instead of Java's dynamic dispatch -- the documented shadow
// limitation (ExoticPotion.h / ExoticScroll.h).
StoneOfIntuition::StoneOfIntuition() {
	image_ = sprites::ItemSpriteSheet::STONE_INTUITION;
}

bool StoneOfIntuition::usableOnItem(Item& item) const {
	if (item.isInstanceOf(kRingName)) {
		return !static_cast<rings::Ring&>(item).isKnown();
	}
	if (item.isInstanceOf(kPotionName)) {
		return !static_cast<potions::Potion&>(item).isKnown();
	}
	if (item.isInstanceOf(kScrollName)) {
		return !static_cast<scrolls::Scroll&>(item).isKnown();
	}
	return false;
}

// Java (:70-75): GameScene.show(new WndGuess(item));
void StoneOfIntuition::onItemSelected(Item& item) {
	(void)item;
	unportedMethod("StoneOfIntuition::onItemSelected",
	               "WndGuess (the guessing window)");
}

// Java (:77-88).
spd::String StoneOfIntuition::desc() {
	spd::String text = InventoryStone::desc();
	if (Dungeon::hero != nullptr) {
		if (Dungeon::hero->buff(kIntuitionUseTrackerName) == nullptr) {
			text = text + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "break_info");
		} else {
			text = text + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "break_warn");
		}
	}
	return text;
}

// ---------------------------------------------------------------------------
// IntuitionUseTracker (:90)
// ---------------------------------------------------------------------------

StoneOfIntuition::IntuitionUseTracker::IntuitionUseTracker() {
	revivePersists = true;
}

const char* StoneOfIntuition::IntuitionUseTracker::javaClassName() const {
	return kIntuitionUseTrackerName;
}

bool StoneOfIntuition::IntuitionUseTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kIntuitionUseTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* StoneOfIntuition::IntuitionUseTracker::messageClass() const {
	static const messages::MessageClass kTrackerClass{
		kIntuitionUseTrackerName, actors::buffs::Buff::messageClass()};
	return &kTrackerClass;
}

// -fno-rtti / Messages seams.

const char* StoneOfIntuition::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfIntuition::staticMessageClass() {
	static const messages::MessageClass kStoneOfIntuitionClass{
		kName, InventoryStone::staticMessageClass()};
	return &kStoneOfIntuitionClass;
}

const messages::MessageClass* StoneOfIntuition::messageClass() const {
	return staticMessageClass();
}

bool StoneOfIntuition::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryStone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfIntuition = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition",
	StoneOfIntuition);

const bool kRegisteredIntuitionUseTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfIntuition$IntuitionUseTracker",
	StoneOfIntuition::IntuitionUseTracker);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
