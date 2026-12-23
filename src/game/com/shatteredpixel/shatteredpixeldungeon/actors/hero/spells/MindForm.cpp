// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. MindForm (SPN v4.0.3), implementation. MindForm.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.MindForm";

// The -fno-rtti downcast Trinity.cpp establishes: a package-prefix check
// rejects the common corrupt case, then Item's own class contract is asked.
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kClassArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor";
// Concrete enchantments/curses and glyphs live under items. but are not Items
// (Weapon.java's / Armor.java's nested family).
const char* const kWeaponEnchantmentsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.";
const char* const kWeaponCursesPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.";
const char* const kArmorGlyphsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.";
const char* const kArmorCursesPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.";

bool startsWith(const char* s, const char* prefix) {
	return std::strncmp(s, prefix, std::strlen(prefix)) == 0;
}

bool isEnchantment(const char* name) {
	return startsWith(name, kWeaponEnchantmentsPrefix) ||
	       startsWith(name, kWeaponCursesPrefix);
}

bool isGlyph(const char* name) {
	return startsWith(name, kArmorGlyphsPrefix) ||
	       startsWith(name, kArmorCursesPrefix);
}

MindForm& mindFormInstance() {
	static MindForm instance;
	return instance;
}

// Java's blind `(Item) effect` casts in wand()/thrown()/onSelect, guarded like
// Trinity::itemOrNull: the mind slot holds Items, and a class under items. that
// is an enchantment/glyph is not one.
items::Item* itemOrNull(const spd::Ref<spd::Bundlable>& raw) {
	if (raw == nullptr) {
		return nullptr;
	}
	const char* const name = raw->javaClassName();
	if (isEnchantment(name) || isGlyph(name)) {
		return nullptr;
	}
	if (!startsWith(name, kItemsPrefix)) {
		return nullptr;
	}
	items::Item* const item = static_cast<items::Item*>(raw.get());
	if (!item->isInstanceOf(kItemName)) {
		return nullptr;
	}
	return item;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Java: ((ClassArmor)Dungeon.hero.belongings.armor()).charge -- the blind cast
// made diagnosable.
items::armor::ClassArmor& requireClassArmor(Hero& hero, const char* where) {
	const spd::Ref<items::armor::Armor> armor = hero.belongings.armor();
	if (armor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Hero.belongings.armor() is null (Java NPE'd on the cast)",
			where);
	}
	if (!armor->isInstanceOf(kClassArmor)) {
		spd::throwJavaException(
			"ClassCastException", "%s: %s cannot be cast to ClassArmor",
			where, armor->javaClassName());
	}
	return static_cast<items::armor::ClassArmor&>(*armor);
}

// Java's anonymous Callback in onSelect: WondrousResin.forcePositive = false.
class ResetForcePositiveCallback
	: public com::watabou::utils::Callback {
public:
	void call() override {
		items::trinkets::WondrousResin::forcePositive = false;
	}
};

// Java's anonymous Callback passed to wand.fx(shot, ...) in onSelect:
//   wand.onZap(shot);
//   if (Random.Float() < WondrousResin.extraCurseEffectChance()) { ... }
//   ((ClassArmor)Dungeon.hero.belongings.armor()).charge -=
//       Trinity.trinityChargeUsePerEffect(wand.getClass());
//   wand.wandUsed();
class MindZapCallback : public com::watabou::utils::Callback {
public:
	MindZapCallback(items::wands::Wand& wand, Hero& hero,
	                const mechanics::Ballistica& shot, int32_t cell)
		: wand_(&wand), hero_(&hero), shot_(shot), cell_(cell) {}

	void call() override {
		wand_->onZap(shot_);
		if (com::watabou::utils::Random::Float() <
		    items::trinkets::WondrousResin::extraCurseEffectChance()) {
			items::trinkets::WondrousResin::forcePositive = true;
			items::wands::CursedWand::cursedZap(
				wand_, hero_,
				mechanics::Ballistica(hero_->pos, cell_,
				                      mechanics::Ballistica::MAGIC_BOLT),
				spd::makeRef<ResetForcePositiveCallback>());
		}
		requireClassArmor(*hero_, "MindForm$targetSelector::onSelect")
			.charge -=
			abilities::cleric::Trinity::trinityChargeUsePerEffect(*wand_);
		wand_->wandUsed();
	}

private:
	items::wands::Wand* wand_;
	Hero* hero_;
	mechanics::Ballistica shot_;
	int32_t cell_;
};

}  // namespace

MindForm& MindForm::INSTANCE = mindFormInstance();

// ---------------------------------------------------------------------------
// MindForm$targetSelector (:86-174).
// ---------------------------------------------------------------------------

// Java (:90-92).
void MindForm::targetSelector::setEffect(spd::Ref<spd::Bundlable> effect) {
	effect_ = effect;
}

spd::Ref<spd::Bundlable> MindForm::targetSelector::effect() const {
	return effect_;
}

// Java (:94-102).
items::wands::Wand* MindForm::targetSelector::wand() {
	items::Item* const item = itemOrNull(effect_);
	if (item == nullptr || !item->isInstanceOf(kWand)) {
		return nullptr;
	}
	items::wands::Wand& wand = static_cast<items::wands::Wand&>(*item);
	wand.level(effectLevel());
	wand.curCharges = wand.maxCharges;
	wand.identify(false);
	return &wand;
}

// Java (:104-113).
items::weapon::missiles::MissileWeapon* MindForm::targetSelector::thrown() {
	items::Item* const item = itemOrNull(effect_);
	if (item == nullptr || !item->isInstanceOf(kMissileWeapon)) {
		return nullptr;
	}
	items::weapon::missiles::MissileWeapon& missile =
		static_cast<items::weapon::missiles::MissileWeapon&>(*item);
	missile.level(effectLevel());
	missile.repair(100.0f);
	missile.identify(false);
	missile.spawnedForEffect = true;
	return &missile;
}

// Java (:115-164).
void MindForm::targetSelector::onSelect(std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	if (wand() != nullptr) {
		Hero& hero = requireHero("MindForm$targetSelector::onSelect");
		items::wands::Wand* const w = wand();
		if (w->tryToZap(&hero, *target)) {
			const mechanics::Ballistica shot(
				hero.pos, *target, w->collisionProperties(*target));
			if (!shot.collisionPos.has_value()) {
				spd::throwJavaException(
					"NullPointerException",
					"MindForm$targetSelector::onSelect: "
					"Ballistica.collisionPos is null (Java unboxed it)");
			}
			const int32_t cell = *shot.collisionPos;

			if (*target == hero.pos || cell == hero.pos) {
				utils::GLog::i(messages::Messages::get(
					items::wands::Wand::staticMessageClass(),
					"self_target"));
				return;
			}

			// Java: Dungeon.hero.sprite.zap(cell); -- headless has no sprite.
			if (static_cast<Char&>(hero).sprite != nullptr) {
				static_cast<Char&>(hero).sprite->zap(cell);
			}

			// Java: attempts to target the cell aimed at if something is
			// there, otherwise targets the collision pos.
			if (actors::Actor::findChar(*target) != nullptr) {
				ui::QuickSlotButton::target(
					actors::Actor::findChar(*target));
			} else {
				ui::QuickSlotButton::target(
					actors::Actor::findChar(cell));
			}

			// Java: wand.fx(shot, new Callback() { public void call() {
			// ... }}); -- with no hero sprite fx runs the callback now.
			w->fx(shot, spd::makeRef<MindZapCallback>(*w, hero, shot,
			                                         cell));
		}
	} else if (thrown() != nullptr) {
		Hero& hero = requireHero("MindForm$targetSelector::onSelect");
		items::weapon::missiles::MissileWeapon* const missile = thrown();
		missile->cast(&hero, *target);
		requireClassArmor(hero, "MindForm$targetSelector::onSelect")
			.charge -=
			abilities::cleric::Trinity::trinityChargeUsePerEffect(*missile);
	}
}

// Java (:166-173).
spd::String MindForm::targetSelector::prompt() {
	if (wand() != nullptr) {
		return messages::Messages::get(
			items::wands::Wand::staticMessageClass(), "prompt");
	}
	return messages::Messages::get(items::Item::staticMessageClass(),
	                               "prompt");
}

// ---------------------------------------------------------------------------
// The spell (:47-176).
// ---------------------------------------------------------------------------

// Java (:51-54).
int32_t MindForm::icon() {
	return ui::HeroIcon::MIND_FORM;
}

// Java (:56-59).
spd::String MindForm::desc() {
	Hero& hero = requireHero("MindForm::desc");
	return messages::Messages::get(messageClass(), "desc", itemLevel()) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:61-64).
float MindForm::chargeUse(Hero& hero) {
	(void)hero;
	return 3.0f;
}

// Java (:66-69).
bool MindForm::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::MIND_FORM);
}

// Java (:71-73).
int32_t MindForm::effectLevel() {
	return 2 + requireHero("MindForm::effectLevel")
	               .pointsInTalent(Talent::MIND_FORM);
}

// Java (:75-80).
void MindForm::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	(void)hero;
	// Java: GameScene.show(new Trinity.WndItemtypeSelect(tome, this));
	scenes::GameScene::show(
		spd::makeRef<windows::WndItemtypeSelect>(tome, *this));
}

// Java (:82-84).
int32_t MindForm::itemLevel() {
	return 2 + requireHero("MindForm::itemLevel")
	               .pointsInTalent(Talent::MIND_FORM);
}

const messages::MessageClass* MindForm::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
