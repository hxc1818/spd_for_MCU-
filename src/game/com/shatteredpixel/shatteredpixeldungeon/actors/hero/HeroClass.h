// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroClass (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   HeroClass.java (354 lines)
//
// WHAT THIS IS: the six hero classes, their two subclasses each, the
// Messages-backed title/desc/shortDesc, and the starting loadout
// (initHero/initCommon plus the six class helpers).
//
// REPRESENTATION: scoped enum plus free functions (same decision as
// HeroSubClass.h). Java's `heroClass.title()` is `heroClassTitle(heroClass)`,
// and Java's instance method `initHero(hero)` is `initHero(heroClass, hero)`
// (the one-argument overload reads hero.heroClass, like Java's `this`).
//
// NOT PORTED (each needs unported classes and has no ported caller):
//   * masteryBadge() (:156-172) -- Badges' mastery badges.
//   * spritesheet()/splashArt() (:296-328) -- Assets.
//   * isUnlocked() (:330-348) -- DeviceCompat and Badges.
//   * unlockMsg() (:350-352) -- shortDesc() is ported, the Messages tail is
//     the same lookup pattern.
#pragma once

#include <array>
#include <cstdint>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
class Waterskin;
}  // namespace items
namespace messages {
struct MessageClass;
}  // namespace messages
namespace actors {
namespace hero {

namespace abilities {
class ArmorAbility;
}  // namespace abilities

class Hero;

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

// Java: public ArmorAbility[] armorAbilities() (:279-294). Three entries per
// class, in Java's order. The concrete abilities are all ported; the array
// holds the shared references the registry constructs.
std::array<spd::Ref<abilities::ArmorAbility>, 3> armorAbilities(HeroClass c);

// Java: HeroClass.title() (:263-265).
spd::String heroClassTitle(HeroClass c);
// Java: HeroClass.desc() (:267-269).
spd::String heroClassDesc(HeroClass c);
// Java: HeroClass.shortDesc() (:271-273).
spd::String heroClassShortDesc(HeroClass c);

// Java: public void initHero(Hero hero) (:100-154). `c` is Java's `this`;
// the overload below uses hero.heroClass.
void initHero(HeroClass c, Hero& hero);
// Java's receiver-free spelling: initHero(hero) ==
// initHero(hero.heroClass, hero).
void initHero(Hero& hero);

// The shared opening block of initHero (:102-117): Talent init, ClothArmor,
// Food, VelvetPouch, Waterskin and ScrollOfIdentify. Java keeps the Waterskin
// in a local for the final quickslot placement; the return value is that local.
spd::Ref<items::Waterskin> initCommon(Hero& hero);

// The six class helpers (:174-261).
void initWarrior(Hero& hero);
void initMage(Hero& hero);
void initRogue(Hero& hero);
void initHuntress(Hero& hero);
void initDuelist(Hero& hero);
void initCleric(Hero& hero);

// -fno-rtti message seam, same shape as Item/Buff's messageClass().
const messages::MessageClass* heroClassMessageClass();

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
