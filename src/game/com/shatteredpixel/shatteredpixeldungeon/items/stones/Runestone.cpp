// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// Runestone (SPN v4.0.3), implementation. Runestone.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"

#include <cstddef>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAggression.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAugmentation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfClairvoyance.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfDeepSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfDetectMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfFear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfFlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfIntuition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfShock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
// Nested classes use Java's binary name ('$'): the registry and Messages are
// both keyed by it.
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone$"
	"PlaceHolder";
// onThrow's `this instanceof InventoryStone`: the -fno-rtti form is the class
// name, and InventoryStone::isInstanceOf links its own name onto Runestone's.
const char* const kInventoryStoneName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone";
// onThrow's hero.buff(MagicImmune.class). The buff is unported, so the name
// check can only answer null today; keeping it exact means a future port
// changes the branch without touching this file.
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// Static-archive linkage anchors, one per concrete runestone.
//
// spd_core is a STATIC library: a translation unit nobody references is
// dropped, and each StoneOf*.cpp carries its SPD_REGISTER_CLASS initializer
// (and the nested buff registrations) at static-init time. Nothing else in the
// library constructs a stone by type -- callers reach them through the class
// registry by dotted name -- so without a real symbol reference their objects
// would vanish and the registry would keep the generated unportedClass() stubs.
// These never-called thunks supply the missing references (constructing a
// stone names its vtable), and the volatile reads in onThrow() stop the
// optimiser from discarding them: a plain `(void)` is dropped at -O2
// (GrippingTrap.cpp's kLinkCripple, verified with clang -O2).
spd::Ref<StoneOfAggression> (*volatile const kLinkStoneOfAggression)() = []() {
	return spd::makeRef<StoneOfAggression>();
};
spd::Ref<StoneOfAugmentation> (*volatile const kLinkStoneOfAugmentation)() =
	[]() { return spd::makeRef<StoneOfAugmentation>(); };
spd::Ref<StoneOfBlast> (*volatile const kLinkStoneOfBlast)() = []() {
	return spd::makeRef<StoneOfBlast>();
};
spd::Ref<StoneOfBlink> (*volatile const kLinkStoneOfBlink)() = []() {
	return spd::makeRef<StoneOfBlink>();
};
spd::Ref<StoneOfClairvoyance> (*volatile const kLinkStoneOfClairvoyance)() =
	[]() { return spd::makeRef<StoneOfClairvoyance>(); };
spd::Ref<StoneOfDeepSleep> (*volatile const kLinkStoneOfDeepSleep)() = []() {
	return spd::makeRef<StoneOfDeepSleep>();
};
spd::Ref<StoneOfDetectMagic> (*volatile const kLinkStoneOfDetectMagic)() =
	[]() { return spd::makeRef<StoneOfDetectMagic>(); };
spd::Ref<StoneOfEnchantment> (*volatile const kLinkStoneOfEnchantment)() =
	[]() { return spd::makeRef<StoneOfEnchantment>(); };
spd::Ref<StoneOfFear> (*volatile const kLinkStoneOfFear)() = []() {
	return spd::makeRef<StoneOfFear>();
};
spd::Ref<StoneOfFlock> (*volatile const kLinkStoneOfFlock)() = []() {
	return spd::makeRef<StoneOfFlock>();
};
spd::Ref<StoneOfIntuition> (*volatile const kLinkStoneOfIntuition)() = []() {
	return spd::makeRef<StoneOfIntuition>();
};
spd::Ref<StoneOfShock> (*volatile const kLinkStoneOfShock)() = []() {
	return spd::makeRef<StoneOfShock>();
};

}  // namespace

// Java (:35-38).
Runestone::Runestone() {
	stackable = true;
	defaultAction_ = spd::String(AC_THROW);
}

// Java (:43-46).
void Runestone::anonymize() {
	if (!isKnown()) {
		image_ = sprites::ItemSpriteSheet::STONE_HOLDER;
	}
	anonymous = true;
}

// Java (:48-64). Java's condition is
//   this instanceof InventoryStone ||
//   Dungeon.hero.buff(MagicImmune.class) != null ||
//   (Dungeon.level.pit[cell] && Actor.findChar(cell) == null)
// evaluated left to right with short-circuiting, so `drop` is exactly Java's.
void Runestone::onThrow(int32_t cell) {
	// Linker anchors, not calls: keep every concrete runestone's translation
	// unit (and its registry initializers) in the static archive. See the
	// kLinkStoneOf* comment above.
	(void)kLinkStoneOfAggression;
	(void)kLinkStoneOfAugmentation;
	(void)kLinkStoneOfBlast;
	(void)kLinkStoneOfBlink;
	(void)kLinkStoneOfClairvoyance;
	(void)kLinkStoneOfDeepSleep;
	(void)kLinkStoneOfDetectMagic;
	(void)kLinkStoneOfEnchantment;
	(void)kLinkStoneOfFear;
	(void)kLinkStoneOfFlock;
	(void)kLinkStoneOfIntuition;
	(void)kLinkStoneOfShock;

	bool drop = isInstanceOf(kInventoryStoneName);

	if (!drop) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Runestone::onThrow: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.buff, Runestone.java:52)");
		}
		drop = Dungeon::hero->buff(kMagicImmuneName) != nullptr;
	}

	if (!drop) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Runestone::onThrow: Dungeon.level is null (Java NPE'd at "
				"Dungeon.level.pit, Runestone.java:53)");
		}
		// Java's unchecked array read throws ArrayIndexOutOfBoundsException;
		// std::vector::operator[] would be undefined behaviour.
		if (cell < 0 || cell >= Dungeon::level->length()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Runestone::onThrow: cell %d is outside the level (Java: "
				"Dungeon.level.pit[%d], Runestone.java:53)", cell, cell);
		}
		drop = Dungeon::level->pit[static_cast<size_t>(cell)] != 0 &&
		       actors::Actor::findChar(cell) == nullptr;
	}

	if (drop) {
		if (!anonymous) {
			Item::onThrow(cell);
		}
	} else {
		if (!anonymous) {
			// Catalog.countUse(getClass()) -- Catalog is unported; it only
			// records journal statistics, so this is a TODO like Item::collect's
			// Catalog/Statistics hooks.
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Runestone::onThrow: curUser is null (Java NPE'd inside "
					"Talent.onRunestoneUsed, Runestone.java:58)");
			}
			actors::hero::talent::onRunestoneUsed(
				*curUser, cell, spd::findClass(javaClassName()));
		}
		activate(cell);
		// Dungeon.level is non-null here: this branch was only reached after
		// the pit check above read it (Java evaluates the same condition).
		if (actors::Actor::findChar(cell) == nullptr) {
			Dungeon::level->pressCell(cell);
		}
		actors::buffs::Invisibility::dispel();
	}
}

// Java (:68-71).
bool Runestone::isUpgradable() {
	return false;
}

// Java (:73-76).
bool Runestone::isIdentified() {
	return true;
}

// Java (:78-81).
int Runestone::value() {
	return 15 * quantity();
}

// Java (:83-86).
int Runestone::energyVal() {
	return 3 * quantity();
}

// ---------------------------------------------------------------------------
// PlaceHolder (:88-108)
// ---------------------------------------------------------------------------

// Java (:90-92): `{ image = ItemSpriteSheet.STONE_HOLDER; }`.
Runestone::PlaceHolder::PlaceHolder() {
	image_ = sprites::ItemSpriteSheet::STONE_HOLDER;
}

// Java (:94-97): intentionally does nothing.
void Runestone::PlaceHolder::activate(int32_t cell) {
	(void)cell;
}

// Java (:99-102): any Runestone is similar, including this placeholder.
bool Runestone::PlaceHolder::isSimilar(const Item& item) const {
	return item.isInstanceOf(kName);
}

// Java (:104-107).
spd::String Runestone::PlaceHolder::info() {
	return spd::String();
}

const char* Runestone::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Runestone::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, Runestone::staticMessageClass()};
	return &kPlaceHolderClass;
}

const messages::MessageClass* Runestone::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Runestone::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Runestone::javaClassName() const {
	return kName;
}

// Java chain: Runestone -> Item -> java.lang.Object.
const messages::MessageClass* Runestone::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kRunestoneClass{kName, &kItemClass};
	return &kRunestoneClass;
}

const messages::MessageClass* Runestone::messageClass() const {
	return staticMessageClass();
}

bool Runestone::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). Runestone itself is
// abstract, so it has no registry entry.
namespace {

const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone$"
	"PlaceHolder",
	Runestone::PlaceHolder);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
