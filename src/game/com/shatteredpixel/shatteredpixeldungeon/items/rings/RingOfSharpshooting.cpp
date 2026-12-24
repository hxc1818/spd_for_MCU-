// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting
// (SPN v4.0.3), implementation. RingOfSharpshooting.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfSharpshooting.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfSharpshooting$Aim";
// Java's RingOfMight.Might.class. The class is hand-ported in RingOfMight.cpp;
// a Class is its binary name in this port.
const char* const kMightBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight$Might";

// Java's superclass chain of the nested buff:
//   Aim -> Ring$RingBuff -> Buff -> Actor -> Object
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
RingOfSharpshooting::RingOfSharpshooting() {
	icon = sprites::ItemSpriteSheet::Icons::RING_SHARPSHOOT;
	buffClassName = kBuffName;
}

// Java (:39-41): (int)(LVL_FACTOR*bonus) -- float product, truncated toward
// zero like Java's cast.
int32_t RingOfSharpshooting::levelDamageBonus(int32_t bonus) {
	return spd::Math::toInt(LVL_FACTOR * static_cast<float>(bonus));
}

// Java (:43-45): the Char overload reads the BUFFED bonus of Aim.
int32_t RingOfSharpshooting::levelDamageBonus(actors::Char& target) {
	return levelDamageBonus(Ring::getBuffedBonus(target, kBuffName));
}

// Java (:50-52): (float)Math.pow(DUR_FACTOR, bonus).
float RingOfSharpshooting::durabilityMultiplier(int32_t bonus) {
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(DUR_FACTOR), static_cast<double>(bonus)));
}

// Java (:54-56): the Char overload uses getBonus (NOT getBuffedBonus), exactly
// like Java -- durability ignores temporary levels.
float RingOfSharpshooting::durabilityMultiplier(actors::Char& target) {
	return durabilityMultiplier(Ring::getBonus(target, kBuffName));
}

// Java (:58-61).
spd::Ref<Ring::RingBuff> RingOfSharpshooting::buff() {
	return spd::makeRef<Aim>();
}

// Java (:65-83).
spd::String RingOfSharpshooting::statsInfo() {
	if (isIdentified()) {
		spd::String info = messages::Messages::get(
			messageClass(), "stats", levelDamageBonus(soloBonus()),
			messages::Messages::decimalFormat(
				"#.##",
				100.0f * (durabilityMultiplier(soloBuffedBonus()) - 1.0f)));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   levelDamageBonus(
						   Ring::getBonus(*Dungeon::hero, kMightBuffName)),
					   messages::Messages::decimalFormat(
						   "#.##",
						   100.0f *
							   (durabilityMultiplier(
									combinedBuffedBonus(*Dungeon::hero)) -
								1.0f)));
		}
		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats", levelDamageBonus(1),
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (durabilityMultiplier(1) - 1.0f)));
	}
}

// Java (:85-89). A cursed ring lowers the shown level by 3 (floor -1).
spd::String RingOfSharpshooting::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return spd::String(std::to_string(levelDamageBonus(level + 1)));
}

// Java (:91-95).
spd::String RingOfSharpshooting::upgradeStat2(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return messages::Messages::decimalFormat(
	           "#.##", 100.0f * (durabilityMultiplier(level + 1) - 1.0f)) +
	       spd::String("%");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfSharpshooting::Aim::javaClassName() const {
	return kBuffName;
}

const messages::MessageClass*
RingOfSharpshooting::Aim::staticMessageClass() {
	static const messages::MessageClass kChain{kBuffName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfSharpshooting::Aim::messageClass() const {
	return staticMessageClass();
}

bool RingOfSharpshooting::Aim::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

const char* RingOfSharpshooting::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfSharpshooting::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfSharpshooting::messageClass() const {
	return staticMessageClass();
}

bool RingOfSharpshooting::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfSharpshooting = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting",
	RingOfSharpshooting);
const bool kRegisteredRingOfSharpshootingAim = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfSharpshooting$Aim",
	RingOfSharpshooting::Aim);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfSharpshooting> (*volatile const kLinkRingOfSharpshooting)() =
	[]() { return spd::Ref<RingOfSharpshooting>(new RingOfSharpshooting()); };

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
