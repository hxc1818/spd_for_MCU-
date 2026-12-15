// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MagicImmune (SPN v4.0.3), implementation. MagicImmune.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// AntiMagic.RESISTS, reduced to the members that have a C++ class in this
// tree. Every name below is the class's own javaClassName().
const char* const kMagicalSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kDegrade =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";

// Linker anchors: the immunity list names these buffs only as dotted strings,
// so a static archive would drop their TUs and registrations. The
// never-invoked thunks keep them; the volatile reads in the constructor keep
// the thunks (BlobImmunity.cpp's rule).
spd::Ref<MagicalSleep> (*volatile const kLinkMagicalSleep)() = []() {
	return spd::makeRef<MagicalSleep>();
};
spd::Ref<Charm> (*volatile const kLinkCharm)() = []() {
	return spd::makeRef<Charm>();
};
spd::Ref<Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<Weakness>();
};
spd::Ref<Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<Vulnerable>();
};
spd::Ref<Hex> (*volatile const kLinkHex)() = []() {
	return spd::makeRef<Hex>();
};
spd::Ref<Degrade> (*volatile const kLinkDegrade)() = []() {
	return spd::makeRef<Degrade>();
};

}  // namespace

// Java's two instance initializers (:34-37 POSITIVE + announced, :39-42
// immunities.addAll(AntiMagic.RESISTS)).
MagicImmune::MagicImmune() {
	type = buffType::POSITIVE;
	announced = true;

	// ONLY PORTED BUFFS ARE LISTED. AntiMagic is unported, and the rest of
	// RESISTS (the wands, traps, glyphs, ChaliceOfBlood, ...) has no C++
	// class in this tree; a name no object can answer to would be dead data
	// (BlobImmunity.h's rule). When those classes are ported, their names
	// join this list.
	immunities_.add(spd::String(kMagicalSleep));
	immunities_.add(spd::String(kCharm));
	immunities_.add(spd::String(kWeakness));
	immunities_.add(spd::String(kVulnerable));
	immunities_.add(spd::String(kHex));
	immunities_.add(spd::String(kDegrade));

	(void)kLinkMagicalSleep;
	(void)kLinkCharm;
	(void)kLinkWeakness;
	(void)kLinkVulnerable;
	(void)kLinkHex;
	(void)kLinkDegrade;
}

// Java (:44-62).
bool MagicImmune::attachTo(Char& target) {
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}

	const spd::ArrayList<spd::String> immunityList = immunities();
	for (const spd::Ref<Buff>& b : target.buffs()) {
		for (const spd::String& immunity : immunityList) {
			// Java: b.getClass().isAssignableFrom(immunity) -- "immunity's
			// class is b's class or a subclass of it". The -fno-rtti seam
			// answers the mirror question, b instanceof immunity: identical
			// for the exact-class hits this list is made of (every entry is
			// a concrete leaf buff class), and the only divergence is a bare
			// base-class instance (Buff/FlavourBuff), which no game code
			// attaches.
			if (b->isInstanceOf(immunity.c_str())) {
				b->detach();
				break;
			}
		}
	}

	if (hero::Hero* const hero = target.asHero()) {
		hero->updateHT(false);
	}
	return true;
}

// Java (:64-69): super.detach(), then a Hero's HT refresh. `null instanceof
// Hero` is false in Java, so a null target does nothing.
void MagicImmune::detach() {
	FlavourBuff::detach();
	if (target == nullptr) {
		return;
	}
	if (hero::Hero* const hero = target->asHero()) {
		hero->updateHT(false);
	}
}

// Java (:72-74).
int32_t MagicImmune::icon() {
	return ui::BuffIndicator::COMBO;
}

// Java (:77-79): icon.hardlight(0, 1, 0).
void MagicImmune::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 1.0f, 0.0f);
}

// Java (:82-84).
float MagicImmune::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* MagicImmune::javaClassName() const {
	return kName;
}

bool MagicImmune::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MagicImmune::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune",
	MagicImmune);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
