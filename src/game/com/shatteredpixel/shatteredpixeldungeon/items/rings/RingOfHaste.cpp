// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste
// (SPN v4.0.3), implementation. RingOfHaste.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfHaste.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste$Haste";

// Java's superclass chain of the nested buff:
//   Haste -> Ring$RingBuff -> Buff -> Actor -> Object
// A RingBuff is an INNER class of Ring, not a Ring subclass, so Ring itself is
// not in this chain (the generated stub's chain, reproduced exactly).
const messages::MessageClass* ringBuffParentChain() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
		&kActorClass};
	static const messages::MessageClass kRingBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff",
		&kBuffClass};
	return &kRingBuffClass;
}

}  // namespace

// Java (:31-34): the instance initializer. icon is an unported asset id (see
// the header), so only the buffClass assignment is representable.
RingOfHaste::RingOfHaste() {
	icon = sprites::ItemSpriteSheet::Icons::RING_HASTE;
	buffClassName = kBuffName;
}

// Java (:39-41): (float)Math.pow(SPD_FACTOR, bonus). Math.pow works in double
// and the result is narrowed to float -- reproduced exactly.
float RingOfHaste::speedMultiplier(int32_t bonus) {
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(SPD_FACTOR), static_cast<double>(bonus)));
}

// Java (:43-45): the Char overload reads the BUFFED bonus of Haste.
float RingOfHaste::speedMultiplier(actors::Char& target) {
	return speedMultiplier(Ring::getBuffedBonus(target, kBuffName));
}

// Java (:47-50).
spd::Ref<Ring::RingBuff> RingOfHaste::buff() {
	return spd::makeRef<Haste>();
}

// Java (:54-69). Every arithmetic step after the multiplier is Java's float
// expression, widened to double only at decimalFormat's parameter.
spd::String RingOfHaste::statsInfo() {
	if (isIdentified()) {
		spd::String info = messages::Messages::get(
			messageClass(), "stats",
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (speedMultiplier(soloBuffedBonus()) - 1.0f)));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   messages::Messages::decimalFormat(
						   "#.##",
						   100.0f *
							   (speedMultiplier(combinedBuffedBonus(*Dungeon::hero)) -
								1.0f)));
		}

		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats",
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (speedMultiplier(1) - 1.0f)));
	}
}

// Java (:71-75). A cursed ring lowers the shown level by 3 (floor -1).
spd::String RingOfHaste::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return messages::Messages::decimalFormat(
	           "#.##", 100.0f * (speedMultiplier(level + 1) - 1.0f)) +
	       spd::String("%");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfHaste::Haste::javaClassName() const {
	return kBuffName;
}

const messages::MessageClass* RingOfHaste::Haste::staticMessageClass() {
	static const messages::MessageClass kChain{kBuffName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfHaste::Haste::messageClass() const {
	return staticMessageClass();
}

bool RingOfHaste::Haste::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

const char* RingOfHaste::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfHaste::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfHaste::messageClass() const {
	return staticMessageClass();
}

bool RingOfHaste::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfHaste = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste", RingOfHaste);
const bool kRegisteredRingOfHasteHaste = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste$Haste", RingOfHaste::Haste);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfHaste> (*volatile const kLinkRingOfHaste)() = []() {
	return spd::Ref<RingOfHaste>(new RingOfHaste());
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
