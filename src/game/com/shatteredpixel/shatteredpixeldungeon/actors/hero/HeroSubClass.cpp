// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroSubClass (SPN v4.0.3), HEADLESS CORE. See HeroSubClass.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

// Java: the enum constants' name(), declaration order (:33-51).
const char* const HERO_SUB_CLASS_NAMES[HERO_SUB_CLASS_COUNT] = {
	"NONE",     "BERSERKER", "GLADIATOR", "BATTLEMAGE", "WARLOCK",
	"ASSASSIN", "FREERUNNER", "SNIPER",    "WARDEN",     "CHAMPION",
	"MONK",     "PRIEST",    "PALADIN",
};

const char* heroSubClassName(HeroSubClass c) {
	const int32_t i = static_cast<int32_t>(c);
	if (i < 0 || i >= HERO_SUB_CLASS_COUNT) {
		spd::throwJavaException("IllegalArgumentException",
		                        "HeroSubClass ordinal %d is out of range", i);
	}
	return HERO_SUB_CLASS_NAMES[i];
}

HeroSubClass heroSubClassValueOf(const char* name) {
	if (name != nullptr) {
		for (int32_t i = 0; i < HERO_SUB_CLASS_COUNT; ++i) {
			if (std::strcmp(name, HERO_SUB_CLASS_NAMES[i]) == 0) {
				return static_cast<HeroSubClass>(i);
			}
		}
	}
	return HeroSubClass::NONE;
}

// Java: HeroSubClass's superclass is java.lang.Enum, which has no messages;
// the chain ends here (null superclass == Object).
const messages::MessageClass* heroSubClassMessageClass() {
	static const messages::MessageClass kHeroSubClass = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.HeroSubClass",
		nullptr};
	return &kHeroSubClass;
}

spd::String heroSubClassTitle(HeroSubClass c) {
	// Java: Messages.get(this, name()) (:60).
	return messages::Messages::get(heroSubClassMessageClass(),
	                               heroSubClassName(c));
}

spd::String heroSubClassShortDesc(HeroSubClass c) {
	// Java: Messages.get(this, name()+"_short_desc") (:64).
	return messages::Messages::get(heroSubClassMessageClass(),
	                               spd::String(heroSubClassName(c)) +
	                                   "_short_desc");
}

spd::String heroSubClassDesc(HeroSubClass c) {
	// Java (:67-82): the BATTLEMAGE branch appends the staff's wand text only
	// when Game.scene() is a GameScene -- headless it is not, so Java returns
	// the plain desc exactly as below. The staff-append branch is unported
	// (MagesStaff, Dungeon.hero, GameScene).
	return messages::Messages::get(heroSubClassMessageClass(),
	                               spd::String(heroSubClassName(c)) + "_desc");
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
