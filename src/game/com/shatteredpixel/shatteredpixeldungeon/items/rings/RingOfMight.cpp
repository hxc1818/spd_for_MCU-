// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight
// (SPN v4.0.3), implementation. RingOfMight.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"

#include <cstring>
#include <string>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight$Might";

// Java's superclass chain of the nested buff:
//   Might -> Ring$RingBuff -> Buff -> Actor -> Object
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

}  // namespace

// Java (:33-36): the instance initializer. icon is an unported asset id (see
// the header), so only the buffClass assignment is representable.
RingOfMight::RingOfMight() {
	icon = sprites::ItemSpriteSheet::Icons::RING_MIGHT;
	buffClassName = kBuffName;
}

// Java (:41-43): (int)(STR_FACTOR*bonus) -- float product, truncated toward
// zero like Java's cast.
int32_t RingOfMight::strengthBonus(int32_t bonus) {
	return spd::Math::toInt(STR_FACTOR * static_cast<float>(bonus));
}

// Java (:46-48): the Char overload uses getBonus (regular, not buffed).
int32_t RingOfMight::strengthBonus(actors::Char& target) {
	return strengthBonus(Ring::getBonus(target, kBuffName));
}

// Java (:53-55): (float)Math.pow(HT_FACTOR, bonus).
float RingOfMight::HTMultiplier(int32_t bonus) {
	return static_cast<float>(spd::Math::pow(
		static_cast<double>(HT_FACTOR), static_cast<double>(bonus)));
}

// Java (:57-59): the Char overload uses getBuffedBonus.
float RingOfMight::HTMultiplier(actors::Char& target) {
	return HTMultiplier(Ring::getBuffedBonus(target, kBuffName));
}

// Java (:61-64).
spd::Ref<Ring::RingBuff> RingOfMight::buff() {
	return spd::makeRef<Might>();
}

// Java (:68-86).
spd::String RingOfMight::statsInfo() {
	if (isIdentified()) {
		spd::String info = messages::Messages::get(
			messageClass(), "stats", strengthBonus(soloBonus()),
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (HTMultiplier(soloBuffedBonus()) - 1.0f)));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   strengthBonus(
						   Ring::getBonus(*Dungeon::hero, kBuffName)),
					   messages::Messages::decimalFormat(
						   "#.##",
						   100.0f *
							   (HTMultiplier(
									combinedBuffedBonus(*Dungeon::hero)) -
								1.0f)));
		}
		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats", strengthBonus(1),
			messages::Messages::decimalFormat(
				"#.##", 100.0f * (HTMultiplier(1) - 1.0f)));
	}
}

// Java (:88-92). A cursed ring lowers the shown level by 3 (floor -1).
spd::String RingOfMight::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return spd::String(std::to_string(strengthBonus(level + 1)));
}

// Java (:94-98).
spd::String RingOfMight::upgradeStat2(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return messages::Messages::decimalFormat(
	           "#.##", 100.0f * (HTMultiplier(level + 1) - 1.0f)) +
	       spd::String("%");
}

// Java (:102-110). super.doEquip is KindofMisc's (partial; see KindofMisc.h).
bool RingOfMight::doEquip(actors::hero::Hero* hero) {
	if (KindofMisc::doEquip(hero)) {
		hero->updateHT(false);
		return true;
	}
	return false;
}

// Java (:112-120). super.doUnequip is Ring's (it also detaches the buff).
bool RingOfMight::doUnequip(actors::hero::Hero* hero, bool collect,
                           bool single) {
	if (Ring::doUnequip(hero, collect, single)) {
		hero->updateHT(false);
		return true;
	}
	return false;
}

// Java (:122-127).
Item& RingOfMight::upgrade() {
	Ring::upgrade();
	updateTargetHT();
	return *this;
}

// Java (:129-134). super.level is Item's; Ring does not override it.
Item& RingOfMight::level(int32_t value) {
	Item::level(value);
	updateTargetHT();
	return *this;
}

// Java (:136-140): if (buff != null && buff.target instanceof Hero)
//                        ((Hero) buff.target).updateHT(false);
void RingOfMight::updateTargetHT() {
	if (buff_ == nullptr || buff_->target == nullptr) {
		return;
	}
	if (actors::hero::Hero* const hero = buff_->target->asHero()) {
		hero->updateHT(false);
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfMight::Might::javaClassName() const {
	return kBuffName;
}

const messages::MessageClass* RingOfMight::Might::staticMessageClass() {
	static const messages::MessageClass kChain{kBuffName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfMight::Might::messageClass() const {
	return staticMessageClass();
}

bool RingOfMight::Might::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

const char* RingOfMight::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfMight::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfMight::messageClass() const {
	return staticMessageClass();
}

bool RingOfMight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfMight = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight",
	RingOfMight);
const bool kRegisteredRingOfMightMight = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight$Might",
	RingOfMight::Might);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfMight> (*volatile const kLinkRingOfMight)() = []() {
	return spd::Ref<RingOfMight>(new RingOfMight());
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
