// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroClass (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   HeroClass.java (354 lines)
//
// WHAT THIS IS: the six hero classes, their two subclasses each, and the
// Messages-backed title/desc/shortDesc. The constant NAMES and ORDER are the
// save format (Bundle stores enum.name()), so HERO_CLASS_NAMES is pinned by
// tests, and subClasses() order is pinned too.
//
// REPRESENTATION: scoped enum plus free functions (same decision as
// HeroSubClass.h). Java's `heroClass.title()` is `heroClassTitle(heroClass)`.
//
// NOT PORTED (each needs unported classes and has no ported caller):
//   * initHero() (:100-154) and the six initXxx helpers (:174-261) -- items,
//     quickslot, Dungeon.LimitedDrops, Talent, Challenges, SPDSettings.
//   * masteryBadge() (:156-172) -- Badges.
//   * armorAbilities() (:279-294) -- the armor-ability classes.
//   * spritesheet()/splashArt() (:296-328) -- Assets.
//   * isUnlocked() (:330-348) -- DeviceCompat and Badges.
//   * unlockMsg() (:350-352) -- shortDesc() is ported, the Messages tail is
//     the same lookup pattern.
#pragma once

#include <array>
#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"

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

// Java's declaration order (HeroClass.java:87-92).
enum class HeroClass : int32_t {
	WARRIOR,
	MAGE,
	ROGUE,
	HUNTRESS,
	DUELIST,
	CLERIC,
};

constexpr int32_t HERO_CLASS_COUNT = 6;

// Java: the enum's implicit values()/name(). Index == static_cast<int>(c).
extern const char* const HERO_CLASS_NAMES[HERO_CLASS_COUNT];

// Java: name() -- the save-format spelling.
const char* heroClassName(HeroClass c);
// Java: Enum.valueOf(HeroClass.class, name). WARRIOR when unknown -- the
// fallback Bundle::getEnum applies (Java's constants[0]).
HeroClass heroClassValueOf(const char* name);

// Java: public HeroSubClass[] subClasses() (:275-277). Two entries, in the
// order the enum constructor passed them (:87-92).
std::array<HeroSubClass, 2> subClasses(HeroClass c);

// Java: HeroClass.title() (:263-265).
spd::String heroClassTitle(HeroClass c);
// Java: HeroClass.desc() (:267-269).
spd::String heroClassDesc(HeroClass c);
// Java: HeroClass.shortDesc() (:271-273).
spd::String heroClassShortDesc(HeroClass c);

// -fno-rtti message seam, same shape as Item/Buff's messageClass().
const messages::MessageClass* heroClassMessageClass();

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
