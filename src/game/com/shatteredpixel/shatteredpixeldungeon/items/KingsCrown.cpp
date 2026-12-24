// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown
// (SPN v4.0.3), implementation. KingsCrown.h owns the port's scope and the
// stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KingsCrown.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChooseAbility.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown";
// Java's `ability instanceof Ratmogrify`. Ratmogrify has no subclasses, so the
// exact runtime name is the same test.
const char* const kRatmogrifyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.Ratmogrify";

}  // namespace

// Java's instance initializer (:48-54). `image = ItemSpriteSheet.CROWN` is an
// unported asset id (the Dagger policy).
KingsCrown::KingsCrown() {
	image_ = sprites::ItemSpriteSheet::CROWN;
	defaultAction_ = spd::String(AC_WEAR);
	unique = true;
}

// Java (:56-61).
spd::ArrayList<spd::String> KingsCrown::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_WEAR));
	return actions;
}

// Java (:63-78).
void KingsCrown::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_WEAR)) {
		curUser = hero;
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"KingsCrown::execute(WEAR): hero is null (Java NPE'd at "
				"hero.belongings, KingsCrown.java:71)");
		}
		if (hero->belongings.armor() != nullptr) {
			// Java: GameScene.show(new WndChooseAbility(this,
			// hero.belongings.armor(), hero));
			scenes::GameScene::show(spd::makeRef<windows::WndChooseAbility>(
				this, hero->belongings.armor().get(), *hero));
		} else {
			// Java: GLog.w(Messages.get(this, "naked"));
			utils::GLog::w(
				messages::Messages::get(messageClass(), "naked"));
		}
	}
}

// Java (:80-83).
bool KingsCrown::isUpgradable() {
	return false;
}

// Java (:85-88).
bool KingsCrown::isIdentified() {
	return true;
}

// Java (:90-127).
void KingsCrown::upgradeArmor(
	actors::hero::Hero* hero, armor::Armor* armor,
	const spd::Ref<actors::hero::abilities::ArmorAbility>& ability) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KingsCrown::upgradeArmor: hero is null (Java NPE'd at "
			"hero.belongings, KingsCrown.java:92)");
	}

	detach(&hero->belongings.backpack);
	// Java: Catalog.countUse(getClass());
	journal::Catalog::countUse(spd::findClass(javaClassName()));

	// Java: hero.sprite.emitter().burst( Speck.factory( Speck.CROWN), 12 );
	if (hero->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const emitter =
			hero->sprite->emitter();
		if (emitter != nullptr) {
			emitter->burst(effects::Speck::factory(effects::Speck::CROWN), 12);
		}
	}

	hero->spend(actors::Actor::TICK);
	hero->busy();

	if (armor != nullptr) {
		// Java: GLog.p(Messages.get(this, ability instanceof Ratmogrify ?
		//     "ratgraded" : "upgraded"));
		utils::GLog::p(messages::Messages::get(
			messageClass(),
			ability != nullptr &&
					std::strcmp(ability->javaClassName(),
			                    kRatmogrifyName) == 0
				? "ratgraded"
				: "upgraded"));

		// Java: ClassArmor classArmor = ClassArmor.upgrade(hero, armor);
		const spd::Ref<armor::ClassArmor> classArmor =
			armor::ClassArmor::upgrade(*hero, *armor);
		if (hero->belongings.armor_.get() == armor) {
			// Java: hero.belongings.armor = classArmor;
			//       ((HeroSprite) hero.sprite).updateArmor();
			//       classArmor.activate(hero);
			hero->belongings.armor_ = classArmor;
			if (hero->sprite != nullptr) {
				static_cast<actors::sprites::HeroSprite*>(hero->sprite)
					->updateArmor();
			}
			classArmor->activate(hero);
		} else {
			armor->detach(&hero->belongings.backpack);
			classArmor->collect(&hero->belongings.backpack);
		}
	}

	hero->armorAbility = ability;
	actors::hero::talent::initArmorTalents(*hero);

	// Java: hero.sprite.operate(hero.pos); Sample.INSTANCE.play(MASTERY);
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}
	watabou::noosa::Sample::instance().play(Assets::Sounds::MASTERY);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* KingsCrown::javaClassName() const {
	return kName;
}

const messages::MessageClass* KingsCrown::staticMessageClass() {
	static const messages::MessageClass kKingsCrownClass{
		kName, Item::staticMessageClass()};
	return &kKingsCrownClass;
}

const messages::MessageClass* KingsCrown::messageClass() const {
	return staticMessageClass();
}

bool KingsCrown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredKingsCrown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown", KingsCrown);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
