// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// MagicalInfusion (SPN v4.0.3), implementation. MagicalInfusion.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/MagicalInfusion.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUpgrade.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.MagicalInfusion";
const char* const kDegrade =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kSpellName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Spell";

// Linker anchor: upgradeItem() names Degrade through the dotted string only,
// so a static archive could drop Degrade.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read in upgradeItem() keeps the
// thunk.
spd::Ref<actors::buffs::Degrade> (*volatile const kLinkDegrade)() = []() {
	return spd::makeRef<actors::buffs::Degrade>();
};

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::detach needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

// Java's instance initializer (:37-44).
MagicalInfusion::MagicalInfusion() {
	image_ = sprites::ItemSpriteSheet::MAGIC_INFUSE;
	unique = true;
	talentFactor = 2.0f;
}

// Java (:47-49).
bool MagicalInfusion::usableOnItem(Item& item) {
	return item.isUpgradable();
}

// Java (:51-55).
void MagicalInfusion::onItemSelected(Item& item) {
	// Java: GameScene.show(new WndUpgrade(this, item, false));
	scenes::GameScene::show(spd::makeRef<windows::WndUpgrade>(
		selfRef(), item.selfRef(), false));
}

// Java (:57-60).
void MagicalInfusion::reShowSelector() {
	curItem = selfRef();
	selectItem();
}

// Java (:62-66), reduced to the spell itself (see the header note).
MagicalInfusion& MagicalInfusion::getSelector() {
	curItem = selfRef();
	return *this;
}

// Java (:68-78).
void MagicalInfusion::useAnimation() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MagicalInfusion::useAnimation: curUser is null (Java NPE'd at "
			"curUser.spend, MagicalInfusion.java:69)");
	}
	curUser->spend(1.0f);
	curUser->busy();
	// Java: (curUser.sprite).operate(curUser.pos);
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(curUser->pos);
	}
	// Java: Sample.INSTANCE.play(Assets.Sounds.READ);
	watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
	actors::buffs::Invisibility::dispel();

	// Java: Catalog.countUse(curItem.getClass());
	if (curItem != nullptr) {
		const spd::Class* const itemClass =
			spd::findClass(curItem->javaClassName());
		if (itemClass != nullptr) {
			journal::Catalog::countUse(itemClass);
		}
		// Java: if (Random.Float() < ((Spell)curItem).talentChance)
		//           Talent.onScrollUsed(curUser, curUser.pos,
		//               ((Spell)curItem).talentFactor, getClass());
		// The draw always happens (Java always draws); the talent call needs
		// the registry entry, which a -fno-rtti miss leaves null.
		if (!curItem->isInstanceOf(kSpellName)) {
			spd::throwJavaException(
				"ClassCastException",
				"MagicalInfusion::useAnimation: %s is not a Spell",
				curItem->javaClassName());
		}
		Spell& curSpell = static_cast<Spell&>(*curItem);
		const float talentRoll = Random::Float();
		const spd::Class* const selfClass = spd::findClass(kName);
		if (talentRoll < curSpell.talentChance && selfClass != nullptr) {
			actors::hero::talent::onScrollUsed(*curUser, curUser->pos,
			                                   curSpell.talentFactor,
			                                   selfClass);
		}
	}
}

// Java (:80-102).
Item& MagicalInfusion::upgradeItem(Item& item) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MagicalInfusion::upgradeItem: curUser is null (Java NPE'd at "
			"curUser, MagicalInfusion.java:82)");
	}
	scrolls::ScrollOfUpgrade::upgrade(curUser);

	(void)kLinkDegrade;
	actors::buffs::Buff::detach(
		requireCharRef(*curUser, "MagicalInfusion::upgradeItem"), kDegrade);

	Item* result = &item;
	if (item.isInstanceOf(kWeapon) &&
	    static_cast<weapon::Weapon&>(item).enchantment != nullptr) {
		result = &static_cast<weapon::Weapon&>(item).upgrade(true);
	} else if (item.isInstanceOf(kArmor) &&
	           static_cast<armor::Armor&>(item).glyph != nullptr) {
		result = &static_cast<armor::Armor&>(item).upgrade(true);
	} else {
		const bool wasCursed = item.cursed;
		const bool wasCurseInfused =
			item.isInstanceOf(kWand) &&
			static_cast<wands::Wand&>(item).curseInfusionBonus;
		result = &item.upgrade();
		if (wasCursed) {
			result->cursed = true;
		}
		if (wasCurseInfused) {
			static_cast<wands::Wand&>(*result).curseInfusionBonus = true;
		}
	}

	// Java: GLog.p(Messages.get(this, "infuse"));
	utils::GLog::p(messages::Messages::get(messageClass(), "infuse"));
	// Java: Badges.validateItemLevelAquired(item);
	Badges::validateItemLevelAquired(*result);
	// Java: Catalog.countUse(item.getClass());
	if (const spd::Class* const itemClass =
	        spd::findClass(result->javaClassName())) {
		journal::Catalog::countUse(itemClass);
	}

	Statistics::upgradesUsed++;

	return *result;
}

// Java (:104-107).
int MagicalInfusion::value() {
	return 60 * quantity();
}

// Java (:109-112).
int MagicalInfusion::energyVal() {
	return 12 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MagicalInfusion::javaClassName() const {
	return kName;
}

const messages::MessageClass* MagicalInfusion::staticMessageClass() {
	static const messages::MessageClass kMagicalInfusionClass{
		kName, InventorySpell::staticMessageClass()};
	return &kMagicalInfusionClass;
}

const messages::MessageClass* MagicalInfusion::messageClass() const {
	return staticMessageClass();
}

bool MagicalInfusion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventorySpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredMagicalInfusion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.MagicalInfusion",
	MagicalInfusion);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
