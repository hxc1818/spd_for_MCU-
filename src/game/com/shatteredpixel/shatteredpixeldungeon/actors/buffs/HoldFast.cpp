// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// HoldFast (SPN v4.0.3), implementation. HoldFast.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

const char* const POS = "pos";

bool isHero(const Char& ch) {
	return std::strcmp(ch.javaClassName(), kHero) == 0;
}

}  // namespace

// Java's instance initializer (:38-40).
HoldFast::HoldFast() {
	type = buffType::POSITIVE;
}

// Java (:44-52): stay only while the target holds its cell.
bool HoldFast::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HoldFast::act: target is null (Java NPE'd at target.pos, "
			"HoldFast.java:46)");
	}
	if (pos != target->pos) {
		detach();
	} else {
		spend(TICK);
	}
	return true;
}

// Java (:54-71).
int32_t HoldFast::armorBonus() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HoldFast::armorBonus: target is null (Java NPE'd at target.pos, "
			"HoldFast.java:55)");
	}
	if (pos == target->pos && isHero(*target)) {
		hero::Hero& heroChar = static_cast<hero::Hero&>(*target);
		int max = 0;
		if (heroChar.heroClass == hero::HeroClass::WARRIOR) {
			max = 6;
		} else {
			const spd::Ref<items::armor::Armor> armor =
				heroChar.belongings.armor();
			if (armor != nullptr) {
				// Armor::buffedLvl() refuses loudly while a hero exists
				// (Item.cpp), which is exactly this branch.
				max = armor->tier + armor->buffedLvl();
			}
		}
		const int points =
			heroChar.pointsInTalent(hero::Talent::HOLD_FAST);
		const int block = Random::NormalIntRange(points, 2 * points);
		return spd::Math::min(block, max);
	}
	detach();
	return 0;
}

// Java (:73-89).
float HoldFast::buffDecayFactor(Char& target) {
	const spd::Ref<Buff> buff = target.buff(kName);
	if (buff != nullptr && target.pos == static_cast<HoldFast*>(buff.get())->pos &&
	    isHero(target)) {
		const hero::Hero& heroChar = static_cast<const hero::Hero&>(target);
		switch (heroChar.pointsInTalent(hero::Talent::HOLD_FAST)) {
		case 1:
			return 0.5f;
		case 2:
			return 0.25f;
		case 3:
			return 0.0f;
		default:
			break;
		}
	} else if (buff != nullptr) {
		buff->detach();
	}
	return 1.0f;
}

// Java (:91-94): shares BuffIndicator.ARMOR.
int32_t HoldFast::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:96-99): icon.hardlight(1.9f, 2.4f, 3.25f).
void HoldFast::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.9f, 2.4f, 3.25f);
}

// Java (:101-107): reads Dungeon.hero, so a null hero is Java's NPE.
spd::String HoldFast::desc() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HoldFast::desc: Dungeon.hero is null (Java NPE'd at "
			"hero.pointsInTalent, HoldFast.java:104)");
	}
	const int points = Dungeon::hero->pointsInTalent(hero::Talent::HOLD_FAST);
	return messages::Messages::get(messageClass(), "desc", points,
	                               2 * points, 25 + 25 * points);
}

// Java (:109-121).
void HoldFast::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(POS, pos);
}

void HoldFast::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	pos = bundle.getInt(POS);
}

const char* HoldFast::javaClassName() const {
	return kName;
}

bool HoldFast::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HoldFast::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast",
	HoldFast);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
