// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// CursingTrap (SPN v4.0.3), implementation. CursingTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CursingTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.CursingTrap";

// The -fno-rtti class-name seams used by Java's instanceof tests.
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kMagesStaff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

// Loud refusal for a dependency that has no port yet (Trap.cpp's policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly (heroFOV, heaps): a null level is
// its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags, int cell,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d], length %d", where, cell,
			static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:46-49).
CursingTrap::CursingTrap() {
	color = VIOLET;
	shape = WAVES;
}

// Java: @Override public void activate() (:51-69)
void CursingTrap::activate() {
	Level& level = requireLevel("CursingTrap::activate");

	// Java: if (Dungeon.level.heroFOV[ pos ]) {
	//           CellEmitter.get(pos).burst(ShadowParticle.UP, 5);
	//           Sample.INSTANCE.play(Assets.Sounds.CURSED); } (:53-56)
	// Particles and audio only: no headless state. The unchecked heroFOV read
	// stays real.
	if (flagAt(level.heroFOV, pos, "CursingTrap::activate")) {
		// VFX/audio skipped.
	}

	// Java: Heap heap = Dungeon.level.heaps.get( pos );
	//       if (heap != null) for (Item item : heap.items)
	//           if (item.isUpgradable() && !(item instanceof MissileWeapon))
	//               curse(item); (:58-64)
	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap != nullptr) {
		for (const spd::Ref<items::Item>& item : heap->items) {
			if (item->isUpgradable() &&
			    !item->isInstanceOf(kMissileWeapon)) {
				curse(*item);
			}
		}
	}

	// Java: if (Dungeon.hero.pos == pos && !Dungeon.hero.flying) {
	//           curse(Dungeon.hero); } (:66-68)
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CursingTrap::activate: Dungeon.hero is null "
			"(CursingTrap.java:66)");
	}
	if (Dungeon::hero->pos == pos && !Dungeon::hero->flying) {
		curse(*Dungeon::hero);
	}
}

// Java: public static void curse(Hero hero) (:71-114)
void CursingTrap::curse(actors::hero::Hero& hero) {
	// Java: ArrayList<Item> priorityCurse = new ArrayList<>();
	//       ArrayList<Item> canCurse = new ArrayList<>(); (:73-75)
	spd::ArrayList<spd::Ref<items::Item>> priorityCurse;
	spd::ArrayList<spd::Ref<items::Item>> canCurse;

	// Java: KindOfWeapon weapon = hero.belongings.weapon();
	//       if (weapon instanceof Weapon && !(weapon instanceof MagesStaff)) {
	//           if (((Weapon) weapon).enchantment == null)
	//               priorityCurse.add(weapon); else canCurse.add(weapon); }
	// (:77-84)
	spd::Ref<items::KindOfWeapon> weapon = hero.belongings.weapon();
	if (weapon != nullptr && weapon->isInstanceOf(kWeapon) &&
	    !weapon->isInstanceOf(kMagesStaff)) {
		if (static_cast<items::weapon::Weapon&>(*weapon).enchantment ==
		    nullptr) {
			priorityCurse.add(weapon);
		} else {
			canCurse.add(weapon);
		}
	}

	// Java: weapon = hero.belongings.secondWep(); ... the same split (:86-93)
	weapon = hero.belongings.secondWep();
	if (weapon != nullptr && weapon->isInstanceOf(kWeapon) &&
	    !weapon->isInstanceOf(kMagesStaff)) {
		if (static_cast<items::weapon::Weapon&>(*weapon).enchantment ==
		    nullptr) {
			priorityCurse.add(weapon);
		} else {
			canCurse.add(weapon);
		}
	}

	// Java: Armor armor = hero.belongings.armor();
	//       if (armor != null) {
	//           if (armor.glyph == null) priorityCurse.add(armor);
	//           else canCurse.add(armor); } (:95-102)
	const spd::Ref<items::armor::Armor> armor = hero.belongings.armor();
	if (armor != nullptr) {
		if (armor->glyph == nullptr) {
			priorityCurse.add(armor);
		} else {
			canCurse.add(armor);
		}
	}

	// Java: if (!priorityCurse.isEmpty()) {
	//           Collections.shuffle(priorityCurse);
	//           curse(priorityCurse.remove(0));
	//       } else if (!canCurse.isEmpty()) {
	//           Collections.shuffle(canCurse);
	//           curse(canCurse.remove(0)); } (:104-110)
	if (!priorityCurse.isEmpty()) {
		spd::game::com::watabou::utils::Random::shuffle(priorityCurse.vec());
		curse(*priorityCurse.remove(0));
	} else if (!canCurse.isEmpty()) {
		spd::game::com::watabou::utils::Random::shuffle(canCurse.vec());
		curse(*canCurse.remove(0));
	}

	// Java: EquipableItem.equipCursed(hero); (:112)
	items::EquipableItem::equipCursed(&hero);
	// Java: GLog.n( Messages.get(CursingTrap.class, "curse") ); (:113).
	// GLog is ported, but equipCursed above is still a loud stub, so this
	// line stays unreachable and is skipped.
}

// Java: private static void curse(Item item) (:116-132)
void CursingTrap::curse(items::Item& item) {
	// Java: item.cursed = item.cursedKnown = true; (:117)
	item.cursed = item.cursedKnown = true;

	// Java: if (item instanceof Weapon) { Weapon w = (Weapon) item;
	//           if (w.enchantment == null)
	//               w.enchant(Weapon.Enchantment.randomCurse()); } (:119-124)
	if (item.isInstanceOf(kWeapon)) {
		items::weapon::Weapon& w =
			static_cast<items::weapon::Weapon&>(item);
		if (w.enchantment == nullptr) {
			unportedMethod("CursingTrap::curse(weapon)",
			               "Weapon::Enchantment::randomCurse");
		}
	}

	// Java: if (item instanceof Armor) { Armor a = (Armor) item;
	//           if (a.glyph == null) a.inscribe(Armor.Glyph.randomCurse()); }
	// (:125-130)
	if (item.isInstanceOf(kArmor)) {
		items::armor::Armor& a = static_cast<items::armor::Armor&>(item);
		if (a.glyph == nullptr) {
			unportedMethod("CursingTrap::curse(armor)",
			               "Armor::Glyph::randomCurse");
		}
	}

	// Java: Item.updateQuickslot(); (:131) -- sets GameScene's item-display
	// refresh flag (Wave 51).
	items::Item::updateQuickslot();
}

const char* CursingTrap::javaClassName() const {
	return kName;
}

bool CursingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* CursingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.CursingTrap",
	CursingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
