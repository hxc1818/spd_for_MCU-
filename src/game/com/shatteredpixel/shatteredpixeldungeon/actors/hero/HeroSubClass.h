// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroSubClass (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   HeroSubClass.java (88 lines)
//
// WHAT THIS IS: the thirteen subclass constants and their Messages-backed text
// (title/shortDesc/desc). The constant NAMES and ORDER are the save format --
// Bundle stores enum.name() -- so HERO_SUB_CLASS_NAMES is pinned by tests.
//
// REPRESENTATION: Java's enum with methods becomes a scoped enum plus free
// functions. The constants carry no mutable state, and the only per-constant
// data is HeroIcon, a UI int that lives in HeroIcon.h; a class-with-static-
// instances (Dungeon::LimitedDrops) would add static-initialisation order
// hazards for no benefit. The Java call `subClass.title()` is
// `heroSubClassTitle(subClass)`, and `subClass.icon()` is
// `heroSubClassIcon(subClass)`.
//
// icon() IS ported (heroSubClassIcon); HeroIcon.h carries the constants.
// desc()'s BATTLEMAGE branch appends the equipped staff's wand text when the
// active scene is a GameScene (the -fno-rtti static check), and returns the
// plain desc headless, exactly like Java.
#pragma once

#include <cstdint>

#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {
struct MessageClass;
}  // namespace messages
namespace actors {
namespace hero {

// Java's declaration order (HeroSubClass.java:33-51).
enum class HeroSubClass : int32_t {
	NONE,
	BERSERKER,
	GLADIATOR,
	BATTLEMAGE,
	WARLOCK,
	ASSASSIN,
	FREERUNNER,
	SNIPER,
	WARDEN,
	CHAMPION,
	MONK,
	PRIEST,
	PALADIN,
};

constexpr int32_t HERO_SUB_CLASS_COUNT = 13;

// Java: the enum's implicit values()/name(). Index == static_cast<int>(c).
extern const char* const HERO_SUB_CLASS_NAMES[HERO_SUB_CLASS_COUNT];

// Java: name() -- the save-format spelling.
const char* heroSubClassName(HeroSubClass c);
// Java: Enum.valueOf(HeroSubClass.class, name). Returns NONE when the name is
// unknown, the same fallback Bundle::getEnum applies (Java's constants[0]).
HeroSubClass heroSubClassValueOf(const char* name);

// Java: HeroSubClass.title() (:59-61).
spd::String heroSubClassTitle(HeroSubClass c);
// Java: HeroSubClass.shortDesc() (:63-65).
spd::String heroSubClassShortDesc(HeroSubClass c);
// Java: HeroSubClass.desc() (:67-82), including the BATTLEMAGE staff text;
// see the header.
spd::String heroSubClassDesc(HeroSubClass c);

// Java: HeroSubClass.icon() (:84-86). The constants are HeroIcon's.
int32_t heroSubClassIcon(HeroSubClass c);

// -fno-rtti message seam, same shape as Item/Buff's messageClass().
const messages::MessageClass* heroSubClassMessageClass();

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
