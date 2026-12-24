// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements
// (SPN v4.0.3), implementation. RingOfElements.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfElements.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfElements$Resistance";

// Java's superclass chain of the nested buff:
//   Resistance -> Ring$RingBuff -> Buff -> Actor -> Object
// A RingBuff is an INNER class of Ring, not a Ring subclass, so Ring itself is
// not in this chain.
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

// Java's `c.isAssignableFrom(effect)` reduced to the name question: the entry
// names the effect's class exactly (see the header note).
bool resistsName(const char* effectClassName) {
	for (const spd::String& c : RingOfElements::RESISTS()) {
		if (c.equals(effectClassName)) {
			return true;
		}
	}
	return false;
}

}  // namespace

// Java (:89-103): the static HashSet<Class> RESISTS, filled in Java's order.
// AntiMagic.RESISTS is appended last, exactly like Java's addAll. A
// function-local static: the merge reads another translation unit's static
// object, and C++ has no cross-TU initialisation order.
const spd::ArrayList<spd::String>& RingOfElements::RESISTS() {
	static const spd::ArrayList<spd::String> resists = [] {
		spd::ArrayList<spd::String> result;
		// Java (:91-97): buffs.
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion"));
		// Java (:99-100): blobs.
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas"));
		result.add(spd::String(
			"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity"));
		// Java (:102): RESISTS.addAll( AntiMagic.RESISTS ).
		for (const spd::String& name : armor::glyphs::AntiMagic::RESISTS) {
			result.add(name);
		}
		return result;
	}();
	return resists;
}

// Java (:43-46): the instance initializer. icon is an unported asset id (see
// the header), so only the buffClass assignment is representable.
RingOfElements::RingOfElements() {
	icon = sprites::ItemSpriteSheet::Icons::RING_ELEMENTS;
	buffClassName = kBuffName;
}

// Java (:51-53): (float)Math.pow(RESIST_FACTOR, bonus).
float RingOfElements::elementalPowerMultiplier(int32_t bonus) {
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(RESIST_FACTOR), static_cast<double>(bonus)));
}

// Java (:55-57): the Char overload reads the BUFFED bonus of Resistance.
float RingOfElements::elementalPowerMultiplier(actors::Char& target) {
	return elementalPowerMultiplier(Ring::getBuffedBonus(target, kBuffName));
}

// Java (:59-62).
spd::Ref<Ring::RingBuff> RingOfElements::buff() {
	return spd::makeRef<Resistance>();
}

// Java (:66-81). The resistance percentage is 100f * (1f - multiplier).
spd::String RingOfElements::statsInfo() {
	if (isIdentified()) {
		spd::String info = messages::Messages::get(
			messageClass(), "stats",
			messages::Messages::decimalFormat(
				"#.##",
				100.0f * (1.0f -
				          elementalPowerMultiplier(soloBuffedBonus()))));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   messages::Messages::decimalFormat(
						   "#.##",
						   100.0f *
							   (1.0f -
								elementalPowerMultiplier(
									combinedBuffedBonus(*Dungeon::hero)))));
		}

		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats",
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (1.0f - elementalPowerMultiplier(1))));
	}
}

// Java (:83-87). A cursed ring lowers the shown level by 3 (floor -1).
spd::String RingOfElements::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return messages::Messages::decimalFormat(
	           "#.##", 100.0f * (1.0f - elementalPowerMultiplier(level + 1))) +
	       spd::String("%");
}

// Java (:105-118): factor = elementalPowerMultiplier(target); 1f when the
// factor is 1f (no ring); else the factor for a resisted effect, 1f otherwise.
float RingOfElements::resist(actors::Char& target,
                             const char* effectClassName) {
	const float factor = elementalPowerMultiplier(target);
	if (factor == 1.0f) {
		return 1.0f;
	}
	if (resistsName(effectClassName)) {
		return factor;
	}
	return 1.0f;
}

// The instance form: Java's Class comes from effect.getClass(), so the buff
// answers `c.isAssignableFrom(effect)` through isInstanceOf (see the header).
float RingOfElements::resist(actors::Char& target,
                             const actors::buffs::Buff& effect) {
	const float factor = elementalPowerMultiplier(target);
	if (factor == 1.0f) {
		return 1.0f;
	}
	for (const spd::String& c : RESISTS()) {
		if (effect.isInstanceOf(c.c_str())) {
			return factor;
		}
	}
	return 1.0f;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfElements::Resistance::javaClassName() const {
	return kBuffName;
}

const messages::MessageClass*
RingOfElements::Resistance::staticMessageClass() {
	static const messages::MessageClass kChain{kBuffName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfElements::Resistance::messageClass() const {
	return staticMessageClass();
}

bool RingOfElements::Resistance::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

const char* RingOfElements::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfElements::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfElements::messageClass() const {
	return staticMessageClass();
}

bool RingOfElements::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfElements = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements",
	RingOfElements);
const bool kRegisteredRingOfElementsResistance = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfElements$Resistance",
	RingOfElements::Resistance);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfElements> (*volatile const kLinkRingOfElements)() = []() {
	return spd::Ref<RingOfElements>(new RingOfElements());
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
