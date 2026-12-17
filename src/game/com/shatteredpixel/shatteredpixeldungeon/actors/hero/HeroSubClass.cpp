// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroSubClass (SPN v4.0.3), HEADLESS CORE. See HeroSubClass.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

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
	// Java (:67-82). The BATTLEMAGE branch appends the equipped staff's wand
	// text only when Game.scene() is a GameScene. -fno-rtti: the active
	// GameScene, if any, is the scene's own static (the ElementalBlast::desc
	// precedent). Headless (no GameScene) Java returns the plain desc.
	if (c == HeroSubClass::BATTLEMAGE) {
		spd::String desc = messages::Messages::get(
			heroSubClassMessageClass(),
			spd::String(heroSubClassName(c)) + "_desc");
		if (scenes::GameScene::scene != nullptr) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"heroSubClassDesc(BATTLEMAGE): Dungeon.hero is null");
			}
			const spd::Ref<items::Item> staffItem =
				Dungeon::hero->belongings.getItem(
					"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
					"melee.MagesStaff");
			if (staffItem != nullptr) {
				const items::weapon::melee::MagesStaff& staff =
					static_cast<items::weapon::melee::MagesStaff&>(
						*staffItem);
				if (staff.wandClass() != nullptr) {
					desc = desc + "\n\n" +
					       messages::Messages::get(staff.wandClass(),
					                               "bmage_desc");
					desc = desc.replaceAll("_", "");
				}
			}
		}
		return desc;
	}
	return messages::Messages::get(heroSubClassMessageClass(),
	                               spd::String(heroSubClassName(c)) + "_desc");
}

// Java: HeroSubClass.icon() (:84-86), the per-constant HeroIcon field.
int32_t heroSubClassIcon(HeroSubClass c) {
	switch (c) {
	case HeroSubClass::NONE:
		return ui::HeroIcon::NONE;
	case HeroSubClass::BERSERKER:
		return ui::HeroIcon::BERSERKER;
	case HeroSubClass::GLADIATOR:
		return ui::HeroIcon::GLADIATOR;
	case HeroSubClass::BATTLEMAGE:
		return ui::HeroIcon::BATTLEMAGE;
	case HeroSubClass::WARLOCK:
		return ui::HeroIcon::WARLOCK;
	case HeroSubClass::ASSASSIN:
		return ui::HeroIcon::ASSASSIN;
	case HeroSubClass::FREERUNNER:
		return ui::HeroIcon::FREERUNNER;
	case HeroSubClass::SNIPER:
		return ui::HeroIcon::SNIPER;
	case HeroSubClass::WARDEN:
		return ui::HeroIcon::WARDEN;
	case HeroSubClass::CHAMPION:
		return ui::HeroIcon::CHAMPION;
	case HeroSubClass::MONK:
		return ui::HeroIcon::MONK;
	case HeroSubClass::PRIEST:
		return ui::HeroIcon::PRIEST;
	case HeroSubClass::PALADIN:
		return ui::HeroIcon::PALADIN;
	}
	return ui::HeroIcon::NONE;
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
