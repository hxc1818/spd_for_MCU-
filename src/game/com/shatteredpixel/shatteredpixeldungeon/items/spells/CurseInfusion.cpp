// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// CurseInfusion (SPN v4.0.3), implementation. CurseInfusion.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/CurseInfusion.h"

#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.CurseInfusion";
const char* const kEquipableItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kSpiritBow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kRingOfMight =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight";
const char* const kMagesStaff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";

}  // namespace

// Java's instance initializer (:37-41).
CurseInfusion::CurseInfusion() {
	image_ = sprites::ItemSpriteSheet::CURSE_INFUSE;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 4.
	talentChance = 1.0f / 4.0f;
}

// Java (:44-46).
bool CurseInfusion::usableOnItem(Item& item) {
	return (item.isInstanceOf(kEquipableItem) && item.isUpgradable()) ||
	       item.isInstanceOf(kWand) || item.isInstanceOf(kSpiritBow);
}

// Java (:48-92).
void CurseInfusion::onItemSelected(Item& item) {
	// CellEmitter.get(curUser.pos).burst(ShadowParticle.UP, 5) and
	// Sample CURSED -- VFX/audio.

	item.cursed = true;
	if (item.isInstanceOf(kWeapon)) {
		weapon::Weapon& w = static_cast<weapon::Weapon&>(item);
		if (w.enchantment != nullptr) {
			// If freshly applying curse infusion, do not replace an existing
			// curse.
			if (w.hasGoodEnchant() || w.curseInfusionBonus) {
				w.enchant(weapon::Weapon::Enchantment::randomCurse(
					std::vector<const char*>{w.enchantment->javaClassName()}));
			}
		} else {
			w.enchant(weapon::Weapon::Enchantment::randomCurse());
		}
		w.curseInfusionBonus = true;
		if (w.isInstanceOf(kMagesStaff)) {
			static_cast<weapon::melee::MagesStaff&>(w).updateWand(true);
		}
	} else if (item.isInstanceOf(kArmor)) {
		armor::Armor& a = static_cast<armor::Armor&>(item);
		if (a.glyph != nullptr) {
			if (a.hasGoodGlyph() || a.curseInfusionBonus) {
				a.inscribe(armor::Armor::Glyph::randomCurse(
					std::vector<const char*>{a.glyph->javaClassName()}));
			}
		} else {
			a.inscribe(armor::Armor::Glyph::randomCurse());
		}
		a.curseInfusionBonus = true;
	} else if (item.isInstanceOf(kWand)) {
		wands::Wand& wand = static_cast<wands::Wand&>(item);
		wand.curseInfusionBonus = true;
		wand.updateLevel();
	} else if (item.isInstanceOf(kRingOfMight)) {
		// RingOfMight is ported; keep Java's HT refresh for the equipped ring.
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CurseInfusion::onItemSelected: curUser is null (Java NPE'd "
				"at curUser.updateHT, CurseInfusion.java:87)");
		}
		curUser->updateHT(false);
	}
	// Badges.validateItemLevelAquired(item) -- an achievement hook, skipped
	// (the ScrollOfUpgrade policy).
	// Item.updateQuickslot() -- a UI refresh (ported; it flags GameScene's
	// item-display update) with no scene here.
}

// Java (:94-98).
int CurseInfusion::value() {
	return static_cast<int>(60 * (quantity() / 4.0f));
}

// Java (:100-102).
int CurseInfusion::energyVal() {
	return static_cast<int>(12 * (quantity() / 4.0f));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CurseInfusion::javaClassName() const {
	return kName;
}

const messages::MessageClass* CurseInfusion::staticMessageClass() {
	static const messages::MessageClass kCurseInfusionClass{
		kName, InventorySpell::staticMessageClass()};
	return &kCurseInfusionClass;
}

const messages::MessageClass* CurseInfusion::messageClass() const {
	return staticMessageClass();
}

bool CurseInfusion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventorySpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredCurseInfusion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.CurseInfusion",
	CurseInfusion);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
