// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.TengusMask
// (SPN v4.0.3), implementation. TengusMask.h owns the port's scope and the
// stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/TengusMask.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChooseSubclass.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask";
const char* const kPreparationName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";

}  // namespace

// Java's instance initializer (:48-55). `image = ItemSpriteSheet.MASK` is an
// unported asset id (the Dagger policy).
TengusMask::TengusMask() {
	image_ = sprites::ItemSpriteSheet::MASK;
	stackable = false;
	defaultAction_ = spd::String(AC_WEAR);
	unique = true;
}

// Java (:57-62).
spd::ArrayList<spd::String> TengusMask::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_WEAR));
	return actions;
}

// Java (:64-76).
void TengusMask::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_WEAR)) {
		curUser = hero;
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TengusMask::execute(WEAR): hero is null (Java NPE'd at "
				"WndChooseSubclass, TengusMask.java:73)");
		}
		// Java: GameScene.show(new WndChooseSubclass(this, hero));
		scenes::GameScene::show(
			spd::makeRef<windows::WndChooseSubclass>(*this, *hero));
	}
}

// Java (:78-82).
bool TengusMask::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	Badges::validateMastery();
	return Item::doPickUp(hero, pos);
}

// Java (:84-87).
bool TengusMask::isUpgradable() {
	return false;
}

// Java (:89-92).
bool TengusMask::isIdentified() {
	return true;
}

// Java (:94-117).
void TengusMask::choose(actors::hero::HeroSubClass way) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TengusMask::choose: curUser is null (Java NPE'd at "
			"curUser.belongings, TengusMask.java:96)");
	}

	detach(&curUser->belongings.backpack);
	// Java: Catalog.countUse(getClass());
	journal::Catalog::countUse(spd::findClass(javaClassName()));

	curUser->spend(actors::Actor::TICK);
	curUser->busy();

	curUser->subClass = way;
	actors::hero::talent::initSubclassTalents(*curUser);

	if (way == actors::hero::HeroSubClass::ASSASSIN && curUser->invisible > 0) {
		// Java: Buff.affect(curUser, Preparation.class);
		const spd::Ref<actors::Char> curRef =
			curUser->weak_from_this().lock();
		if (!curRef) {
			spd::throwJavaException(
				"IllegalStateException",
				"TengusMask::choose: the hero has no shared owner, so "
				"Buff::affect cannot take a Ref<Char>");
		}
		actors::buffs::Buff::affect<actors::buffs::Preparation>(
			curRef, kPreparationName);
	}

	// Java (:109-115): sprite.operate, Sample MASTERY, the Speck.MASK emitter
	// and GLog.p(Messages.get(this, "used")).
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(curUser->pos);
	}
	watabou::noosa::Sample::instance().play(Assets::Sounds::MASTERY);
	if (curUser->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const e =
			curUser->sprite->centerEmitter();
		if (e != nullptr) {
			e->pos(e->x - 2, e->y - 6, 4, 4);
			e->start(effects::Speck::factory(effects::Speck::MASK), 0.05f, 20);
		}
	}
	utils::GLog::p(messages::Messages::get(messageClass(), "used"));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TengusMask::javaClassName() const {
	return kName;
}

const messages::MessageClass* TengusMask::staticMessageClass() {
	static const messages::MessageClass kTengusMaskClass{
		kName, Item::staticMessageClass()};
	return &kTengusMaskClass;
}

const messages::MessageClass* TengusMask::messageClass() const {
	return staticMessageClass();
}

bool TengusMask::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTengusMask = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask", TengusMask);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
