// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity
// (SPN v4.0.3), implementation. RingOfTenacity.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfTenacity.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity$Tenacity";

// Java's superclass chain of the nested buff:
//   Tenacity -> Ring$RingBuff -> Buff -> Actor -> Object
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
RingOfTenacity::RingOfTenacity() {
	icon = sprites::ItemSpriteSheet::Icons::RING_TENACITY;
	buffClassName = kBuffName;
}

// Java (:39-41): (float)Math.pow(MAX_DMG_FACTOR, bonus).
float RingOfTenacity::maxDamageMultiplier(int32_t bonus) {
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(MAX_DMG_FACTOR), static_cast<double>(bonus)));
}

// Java (:43-45): the Char overload reads the BUFFED bonus of Tenacity.
float RingOfTenacity::maxDamageMultiplier(actors::Char& target) {
	return maxDamageMultiplier(Ring::getBuffedBonus(target, kBuffName));
}

// Java (:47-49): (float)Math.pow(MAX_DMG_FACTOR, bonus*HPPercent). The
// exponent is a float product (int * float), widened only at Math.pow.
float RingOfTenacity::effectiveDamageMultiplier(int32_t bonus,
                                                float HPPercent) {
	const float exponent = static_cast<float>(bonus) * HPPercent;
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(MAX_DMG_FACTOR),
		static_cast<double>(exponent)));
}

// Java (:51-54): missingHPPercent = (float)(HT - HP) / HT.
float RingOfTenacity::effectiveDamageMultiplier(actors::Char& target) {
	const float missingHPPercent =
		static_cast<float>(target.HT - target.HP) /
		static_cast<float>(target.HT);
	return effectiveDamageMultiplier(
		Ring::getBuffedBonus(target, kBuffName), missingHPPercent);
}

// Java (:56-59).
spd::Ref<Ring::RingBuff> RingOfTenacity::buff() {
	return spd::makeRef<Tenacity>();
}

// Java (:63-78). The arithmetic is Java's float expression, widened to double
// only at decimalFormat's parameter.
spd::String RingOfTenacity::statsInfo() {
	if (isIdentified()) {
		spd::String info = messages::Messages::get(
			messageClass(), "stats",
			messages::Messages::decimalFormat(
				"#.##",
				100.0f * (1.0f - maxDamageMultiplier(soloBuffedBonus()))));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   messages::Messages::decimalFormat(
						   "#.##",
						   100.0f *
							   (1.0f -
								maxDamageMultiplier(
									combinedBuffedBonus(*Dungeon::hero)))));
		}

		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats",
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (1.0f - maxDamageMultiplier(1))));
	}
}

// Java (:80-84). A cursed ring lowers the shown level by 3 (floor -1).
spd::String RingOfTenacity::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return messages::Messages::decimalFormat(
	           "#.##", 100.0f * (1.0f - maxDamageMultiplier(level + 1))) +
	       spd::String("%");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfTenacity::Tenacity::javaClassName() const {
	return kBuffName;
}

const messages::MessageClass* RingOfTenacity::Tenacity::staticMessageClass() {
	static const messages::MessageClass kChain{kBuffName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfTenacity::Tenacity::messageClass() const {
	return staticMessageClass();
}

bool RingOfTenacity::Tenacity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

const char* RingOfTenacity::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfTenacity::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfTenacity::messageClass() const {
	return staticMessageClass();
}

bool RingOfTenacity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfTenacity = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity",
	RingOfTenacity);
const bool kRegisteredRingOfTenacityTenacity = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfTenacity$Tenacity",
	RingOfTenacity::Tenacity);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfTenacity> (*volatile const kLinkRingOfTenacity)() = []() {
	return spd::Ref<RingOfTenacity>(new RingOfTenacity());
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
