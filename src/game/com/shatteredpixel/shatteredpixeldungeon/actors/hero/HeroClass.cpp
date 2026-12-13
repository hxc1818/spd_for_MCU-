// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroClass (SPN v4.0.3), HEADLESS CORE. See HeroClass.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

// Java: the enum constants' name(), declaration order (:87-92).
const char* const HERO_CLASS_NAMES[HERO_CLASS_COUNT] = {
	"WARRIOR", "MAGE", "ROGUE", "HUNTRESS", "DUELIST", "CLERIC",
};

const char* heroClassName(HeroClass c) {
	const int32_t i = static_cast<int32_t>(c);
	if (i < 0 || i >= HERO_CLASS_COUNT) {
		spd::throwJavaException("IllegalArgumentException",
		                        "HeroClass ordinal %d is out of range", i);
	}
	return HERO_CLASS_NAMES[i];
}

HeroClass heroClassValueOf(const char* name) {
	if (name != nullptr) {
		for (int32_t i = 0; i < HERO_CLASS_COUNT; ++i) {
			if (std::strcmp(name, HERO_CLASS_NAMES[i]) == 0) {
				return static_cast<HeroClass>(i);
			}
		}
	}
	return HeroClass::WARRIOR;
}

std::array<HeroSubClass, 2> subClasses(HeroClass c) {
	// Java (:87-92): the enum constructor arguments, verbatim.
	switch (c) {
	case HeroClass::WARRIOR:
		return {HeroSubClass::BERSERKER, HeroSubClass::GLADIATOR};
	case HeroClass::MAGE:
		return {HeroSubClass::BATTLEMAGE, HeroSubClass::WARLOCK};
	case HeroClass::ROGUE:
		return {HeroSubClass::ASSASSIN, HeroSubClass::FREERUNNER};
	case HeroClass::HUNTRESS:
		return {HeroSubClass::SNIPER, HeroSubClass::WARDEN};
	case HeroClass::DUELIST:
		return {HeroSubClass::CHAMPION, HeroSubClass::MONK};
	case HeroClass::CLERIC:
		return {HeroSubClass::PRIEST, HeroSubClass::PALADIN};
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "HeroClass ordinal %d is out of range",
	                        static_cast<int32_t>(c));
}

// Java: HeroClass's superclass is java.lang.Enum, which has no messages; the
// chain ends here (null superclass == Object).
const messages::MessageClass* heroClassMessageClass() {
	static const messages::MessageClass kHeroClass = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.HeroClass",
		nullptr};
	return &kHeroClass;
}

spd::String heroClassTitle(HeroClass c) {
	// Java: Messages.get(HeroClass.class, name()) (:264).
	return messages::Messages::get(heroClassMessageClass(), heroClassName(c));
}

spd::String heroClassDesc(HeroClass c) {
	// Java: Messages.get(HeroClass.class, name()+"_desc") (:268).
	return messages::Messages::get(
		heroClassMessageClass(),
		spd::String(heroClassName(c)) + "_desc");
}

spd::String heroClassShortDesc(HeroClass c) {
	// Java: Messages.get(HeroClass.class, name()+"_desc_short") (:272).
	return messages::Messages::get(
		heroClassMessageClass(),
		spd::String(heroClassName(c)) + "_desc_short");
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
