// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// LiquidMetal (SPN v4.0.3), implementation. LiquidMetal.h owns the port's
// scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LiquidMetal.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kDartName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"Dart";
const char* const kMagicalHolsterName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";

// Java dereferences Dungeon.hero unconditionally; a null hero is its NPE.
void requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException", "%s: Dungeon.hero is null", where);
	}
}

}  // namespace

// Java's instance initialiser (:50-58). `image = ItemSpriteSheet.LIQUID_METAL`
// is an unported asset id (the Dagger policy).
LiquidMetal::LiquidMetal() {
	image_ = sprites::ItemSpriteSheet::LIQUID_METAL;
	stackable = true;
	defaultAction_ = spd::String(AC_APPLY);
	bones = true;
}

// Java (:62-67).
spd::ArrayList<spd::String> LiquidMetal::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_APPLY));
	return actions;
}

// Java (:69-80).
void LiquidMetal::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_APPLY)) {
		curUser = hero;
		// Java: GameScene.selectItem(itemSelector); (:77)
		selectItem();
	}
}

// Java's anonymous WndBag.ItemSelector (:115-189), kept as plain methods.

// Java (:118-121).
spd::String LiquidMetal::textPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:128-130): item instanceof MissileWeapon && !(item instanceof Dart).
bool LiquidMetal::itemSelectable(Item& item) {
	return item.isInstanceOf(kMissileWeaponName) &&
	       !item.isInstanceOf(kDartName);
}

// Java (:133-188).
void LiquidMetal::onSelect(Item* item) {
	if (item == nullptr || !item->isInstanceOf(kMissileWeaponName)) {
		return;
	}
	weapon::missiles::MissileWeapon& m =
		static_cast<weapon::missiles::MissileWeapon&>(*item);

	float maxToUse = 5.0f * static_cast<float>(m.tier + 1);
	// Java: maxToUse *= Math.pow(1.35f, m.level()); -- the float literal
	// promotes to double, the product narrows back to float.
	maxToUse = static_cast<float>(
		static_cast<double>(maxToUse) *
		spd::Math::pow(static_cast<double>(1.35f),
		               static_cast<double>(m.level())));

	const float durabilityPerMetal = 100.0f / maxToUse;

	// we remove a tiny amount here to account for rounding errors
	const float percentDurabilityLost = 0.999f - (m.durabilityLeft() / 100.0f);
	const int toUse = spd::Math::toInt(spd::Math::ceil(
		static_cast<double>(maxToUse * percentDurabilityLost)));
	if (toUse == 0 ||
	    spd::Math::ceil(static_cast<double>(m.durabilityLeft() /
	                                        m.durabilityPerUse())) >=
	        spd::Math::ceil(static_cast<double>(m.MAX_DURABILITY /
	                                            m.durabilityPerUse()))) {
		if (m.quantity() < m.defaultQuantity()) {
			if (static_cast<float>(quantity()) * durabilityPerMetal >=
			    m.durabilityPerUse()) {
				m.quantity(m.quantity() + 1);
				if (spd::Math::ceil(static_cast<double>(maxToUse)) <
				    quantity()) {
					const int use = spd::Math::toInt(
						spd::Math::ceil(static_cast<double>(maxToUse)));
					journal::Catalog::countUses(spd::findClass(kName), use);
					utils::GLog::i(messages::Messages::get(
						messageClass(), "apply", use));
					quantity(quantity() - use);
				} else {
					journal::Catalog::countUses(spd::findClass(kName),
					                            quantity());
					m.damage(100.0f);
					m.repair(static_cast<float>(quantity()) *
					             durabilityPerMetal -
					         1.0f);
					utils::GLog::i(messages::Messages::get(
						messageClass(), "apply", quantity()));
					requireHero("LiquidMetal::onSelect");
					detachAll(&Dungeon::hero->belongings.backpack);
				}
			} else {
				utils::GLog::w(
					messages::Messages::get(messageClass(), "already_fixed"));
				return;
			}
		} else {
			utils::GLog::w(
				messages::Messages::get(messageClass(), "already_fixed"));
			return;
		}
	} else if (toUse < quantity()) {
		journal::Catalog::countUses(spd::findClass(kName), toUse);
		m.repair(maxToUse * durabilityPerMetal);
		quantity(quantity() - toUse);
		utils::GLog::i(messages::Messages::get(messageClass(), "apply", toUse));
	} else {
		journal::Catalog::countUses(spd::findClass(kName), quantity());
		m.repair(static_cast<float>(quantity()) * durabilityPerMetal);
		utils::GLog::i(
			messages::Messages::get(messageClass(), "apply", quantity()));
		requireHero("LiquidMetal::onSelect");
		detachAll(&Dungeon::hero->belongings.backpack);
	}

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LiquidMetal::onSelect: curUser is null (Java NPE'd at "
			"curUser.sprite, LiquidMetal.java:183)");
	}
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(curUser->pos);
		watabou::noosa::Sample::instance().play(Assets::Sounds::DRINK);
	}
	Item::updateQuickslot();
	if (curUser->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const emitter =
			curUser->sprite->emitter();
		if (emitter != nullptr) {
			emitter->start(effects::Speck::factory(effects::Speck::LIGHT), 0.1f,
			               10);
		}
	}
}

// Java: GameScene.selectItem(itemSelector).
void LiquidMetal::selectItem() {
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(LiquidMetal& metal) : metal_(metal) {}

		std::string textPrompt() override { return metal_.textPrompt().str(); }

		const spd::Class* preferredBag() override {
			return spd::findClass(kMagicalHolsterName);
		}

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"LiquidMetal::Selector::itemSelectable: item is null "
					"(Java NPE'd in itemSelectable)");
			}
			return metal_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override { metal_.onSelect(item.get()); }

	private:
		LiquidMetal& metal_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// Java (:82-98).
void LiquidMetal::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LiquidMetal::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, LiquidMetal.java:84)");
	}
	levels::Level& level = *Dungeon::level;
	if (cell < 0 || cell >= static_cast<int32_t>(level.map.size())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"LiquidMetal::onThrow: cell %d is outside the level map (%d "
			"cells), LiquidMetal.java:84",
			cell, static_cast<int32_t>(level.map.size()));
	}

	if (level.map[static_cast<size_t>(cell)] == levels::Terrain::WELL ||
	    level.pit[cell]) {
		Item::onThrow(cell);
	} else {
		level.pressCell(cell);
		if (level.heroFOV[cell]) {
			utils::GLog::i(messages::Messages::get(
				potions::Potion::staticMessageClass(), "shatter"));
			watabou::noosa::Sample::instance().play(Assets::Sounds::SHATTER);
			effects::Splash::at(cell, 0xBFBFBF, 5);
		}
	}
}

// Java (:100-103).
bool LiquidMetal::isUpgradable() {
	return false;
}

// Java (:105-108).
bool LiquidMetal::isIdentified() {
	return true;
}

// Java (:110-113).
int LiquidMetal::value() {
	return quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* LiquidMetal::javaClassName() const {
	return kName;
}

const messages::MessageClass* LiquidMetal::staticMessageClass() {
	static const messages::MessageClass kLiquidMetalClass{
		kName, Item::staticMessageClass()};
	return &kLiquidMetalClass;
}

const messages::MessageClass* LiquidMetal::messageClass() const {
	return staticMessageClass();
}

bool LiquidMetal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredLiquidMetal = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal",
	LiquidMetal);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
